#ifndef RETAINING_SCREEN_H
#define RETAINING_SCREEN_H

#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "CountdownAdjuster.h"
#include "LastScreenReader.h"
#include "Overloaded.h"
#include "RegionRedrawer.h"
#include "RetainedZonesEraser.h"
#include "Screen.h"
#include "ScreenAnimator.h"

// Décorateur de `Screen` partagé par les deux producteurs d'écran (`LcdRenderer` et `ScreenLocalFeedback`) : il retient le dernier écran
// effectivement affiché, quel qu'en soit le producteur, pour que l'écran de coupure l'atténue (US-FW-015 CA-2). Il retient aussi les dernières
// propositions, leur en-tête et la zone en évidence (la dernière zone choisie ou la bonne réponse d'un résultat), et les transmet aux écrans qui s'y redessinent : l'adaptateur n'en garde
// plus aucun état. Elles sont effacées quand `LcdRenderer` le demande (`RetainedZonesEraser`, US-FW-013 CA-6) : un résultat MCQ sans propositions retenues est alors un texte plein écran.
// C'est aussi l'animateur de US-FW-016 (CA-3) : `Animate` fait avancer à chaque tour la phase du dernier écran, s'il clignote, et le chrono qu'il porte (US-FW-011 CA-7) : le dernier écran
// retenu montre donc toujours la seconde courante, et l'écran qui le suit la reprend.
class RetainingScreen : public Screen, public LastScreenReader, public RetainedZonesEraser, public ScreenAnimator, public CountdownAdjuster
{
private:
    Screen &screen;
    RegionRedrawer &regionRedrawer;
    std::vector<std::string> zoneTexts;
    ColoredText zonesHeader;
    std::optional<size_t> chosenZone;
    bool chosenZoneIsChoice = false; // la zone retenue est le choix d'un vote (US-FW-011 CA-10), non la bonne réponse d'un résultat ; posé avec elle, lu seulement avec elle
    DimmedScreen dimmed;
    bool connectionLostIsShown = false;
    ScreenModel lastScreen = ScreenUnchanged{};
    TopBar lastTopBar; // celui de `lastScreen` ; avant tout écran, il n'est pas lu
    // Le dernier écran affiché clignote (la zone en évidence, « À toi ! » ou « Validé », US-FW-016 CA-5) : son départ et la phase dessinée. Le départ est l'heure du premier `Animate` qui suit l'affichage,
    // donc celle du tour où l'écran est affiché (CA-3).
    bool blinks = false;
    bool blinkStartPending = false;
    unsigned long blinkStart = 0;
    BlinkPhase drawnPhase = BlinkPhase::Lit;

    static constexpr unsigned long BlinkHalfPeriodMilliseconds = 500;

public:
    RetainingScreen(Screen &screen, RegionRedrawer &regionRedrawer) : screen(screen), regionRedrawer(regionRedrawer)
    {
    }

    const ScreenModel &LastScreen() const override
    {
        return lastScreen;
    }

    // Les propositions retenues sont celles de la question en cours : l'`auth_success` d'une connexion, chaque `question_open` et chaque `question_title` rendus les effacent
    // (US-FW-013 CA-6, décision #212).
    void EraseRetainedZones() override
    {
        zoneTexts.clear();
        chosenZone = std::nullopt;
    }

    // Un `ScreenUnchanged` ne remplace pas l'écran retenu et n'est pas transmis.
    void Display(const TopBar &topBar, const ScreenModel &screenModel) override
    {
        if (std::holds_alternative<ScreenUnchanged>(screenModel))
            return;
        const bool wasConnectionLostShown = connectionLostIsShown;
        connectionLostIsShown = std::holds_alternative<ConnectionLostScreen>(screenModel);
        std::visit(Overloaded{
                       [](const ScreenUnchanged &) {},
                       [this, &topBar](const TextScreen &textScreen)
                       {
                           dimmed = DimmedScreen{textScreen.text.Plain(), {}, std::nullopt};
                           Forward(topBar, textScreen);
                       },
                       [this, &topBar](const QuestionTitleScreen &titleScreen)
                       {
                           // La coupure atténue le titre comme avant la pastille : un texte plein écran (décision #131).
                           dimmed = DimmedScreen{titleScreen.label + " : " + titleScreen.title, {}, std::nullopt};
                           Forward(topBar, titleScreen);
                       },
                       [this, &topBar](const ZonesScreen &zonesScreen)
                       {
                           zoneTexts = zonesScreen.zoneTexts;
                           zonesHeader = zonesScreen.headerText;
                           chosenZone = std::nullopt;
                           dimmed = DimmedScreen{"", zoneTexts, std::nullopt};
                           Forward(topBar, zonesScreen);
                       },
                       [this, &topBar](const MarkedZonesScreen &markedZonesScreen)
                       {
                           // Sans propositions retenues, un résultat MCQ n'a pas de zones à montrer : son texte prend tout l'écran (US-FW-013 CA-6).
                           if (zoneTexts.empty() && !markedZonesScreen.textWithoutZones.empty())
                           {
                               dimmed = DimmedScreen{markedZonesScreen.textWithoutZones.Plain(), {}, std::nullopt};
                               Forward(topBar, TextScreen{markedZonesScreen.textWithoutZones});
                               return;
                           }
                           if (markedZonesScreen.highlightedZone)
                           {
                               chosenZone = markedZonesScreen.highlightedZone;
                               chosenZoneIsChoice = markedZonesScreen.highlightedIsChoice;
                           }
                           const ColoredText header = markedZonesScreen.headerText.empty() ? zonesHeader : markedZonesScreen.headerText;
                           // La coupure peint la zone retenue en or estompé, choix d'un vote ou bonne réponse (dette : `DimmedScreen` ne retient qu'une zone).
                           dimmed = DimmedScreen{"", zoneTexts, chosenZone};
                           // L'appui et l'accusé poursuivent le chrono de l'écran qu'ils remplacent, à la seconde qu'il montrait (US-FW-011 CA-12) ; un résultat n'en a pas (US-FW-013 CA-5).
                           const std::optional<Countdown> countdown = markedZonesScreen.IsResult() ? std::nullopt : ShownCountdown();
                           // `RegionRedrawer` ne reçoit pas le bandeau du haut : la couleur du joueur (US-FW-009 CA-9) voyage dans le modèle.
                           MarkedZonesScreen completed{header, zoneTexts, chosenZone, markedZonesScreen.playerZone, markedZonesScreen.textWithoutZones, chosenZoneIsChoice, topBar.playerColor, countdown};
                           completed.redraw = RedrawFor(topBar, completed);
                           Forward(topBar, completed);
                           if (completed.highlightedZone)
                               StartBlinking();
                       },
                       [this, &topBar](const OutOfGameScreen &outOfGameScreen) { Forward(topBar, outOfGameScreen); },
                       [this, &topBar](const LoginRefusedScreen &loginRefusedScreen) { Forward(topBar, loginRefusedScreen); },
                       [this, &topBar](const PairingScreen &pairingScreen) { Forward(topBar, pairingScreen); },
                       [this, &topBar](const ConfigurationScreen &configurationScreen) { Forward(topBar, configurationScreen); },
                       [this, &topBar](const PodiumScreen &podiumScreen)
                       {
                           dimmed = DimmedScreen{"", {}, std::nullopt, podiumScreen.rows};
                           Forward(topBar, podiumScreen);
                       },
                       [this, &topBar](const SpeedOpeningScreen &openingScreen)
                       {
                           DimTitleOnly(openingScreen.title);
                           Forward(topBar, openingScreen);
                       },
                       [this, &topBar](const StatusBannerScreen &statusBannerScreen)
                       {
                           DimTitleOnly(statusBannerScreen.title);
                           Forward(topBar, statusBannerScreen);
                           if (statusBannerScreen.IsYourTurn())
                               StartBlinking();
                       },
                       [this, &topBar](const BuzzSentScreen &buzzSentScreen)
                       {
                           // Rien n'est atténué à la coupure : ni en-tête, ni disque, ni libellé (US-FW-015 CA-2, décision #118) ; le bouton est inactif.
                           dimmed = DimmedScreen{};
                           // Le chrono de l'ouverture que l'appui remplace, figé à la seconde que le joueur lisait (US-FW-012 CA-3, CA-6, décision #246).
                           BuzzSentScreen completed = buzzSentScreen;
                           completed.countdown = HeldCountdownOfTheOpening();
                           Forward(topBar, completed);
                       },
                       [this, &topBar](const SpeedResultScreen &speedResultScreen)
                       {
                           // Seule la réponse attendue est atténuée, à sa place de l'écran vivant : ni le bandeau d'état ni « Bonne réponse » (US-FW-015 CA-2, décision #118 Q2).
                           dimmed = DimmedScreen{};
                           dimmed.answer = speedResultScreen.answer;
                           Forward(topBar, speedResultScreen);
                           if (speedResultScreen.verdict == SpeedVerdict::Validated)
                               StartBlinking();
                       },
                       [this, &topBar](const TimeUpScreen &timeUpScreen)
                       {
                           // Seuls l'anneau vide et le libellé sont atténués, à leur place de l'écran vivant : l'en-tête est remplacé par le bandeau rouge (US-FW-015 CA-2, décision #118 Q2).
                           dimmed = DimmedScreen{};
                           dimmed.text = timeUpScreen.text;
                           dimmed.timeUp = true;
                           Forward(topBar, timeUpScreen);
                       },
                       [this, &topBar](const WaitingScreen &waitingScreen)
                       {
                           // La coupure atténue l'anneau or, son symbole, le titre et le sous-titre, à leur place de l'écran vivant (US-FW-015 CA-2, décision #135).
                           dimmed = DimmedScreen{};
                           dimmed.waiting = waitingScreen;
                           Forward(topBar, waitingScreen);
                       },
                       [this, &topBar](const GameIntroScreen &gameIntroScreen)
                       {
                           // La coupure atténue le nom du quiz et « N questions », à leur place de l'écran vivant (US-FW-015 CA-2, US-FW-019 CA-5).
                           dimmed = DimmedScreen{};
                           dimmed.gameIntro = gameIntroScreen;
                           Forward(topBar, gameIntroScreen);
                       },
                       [this, &topBar](const RankingScreen &rankingScreen)
                       {
                           // La coupure atténue les lignes du classement et celle du buzzer, à leur place de l'écran vivant ; l'en-tête est remplacé par le bandeau rouge (US-FW-015 CA-2, US-FW-017 CA-10).
                           dimmed = DimmedScreen{};
                           dimmed.ranking = rankingScreen;
                           Forward(topBar, rankingScreen);
                       },
                       [this, &topBar, wasConnectionLostShown](const ConnectionLostScreen &connectionLostScreen)
                       {
                           ConnectionLostScreen completed = connectionLostScreen;
                           completed.dimmed = dimmed;
                           completed.bannerOnly = wasConnectionLostShown;
                           Forward(topBar, completed);
                       }},
                   screenModel);
    }

    // Un tour : la phase du clignotement et la seconde du chrono sont calculées d'abord, l'une sans l'autre (US-FW-016 CA-7), puis ce qui a changé est redessiné. Quand les deux changent au même tour,
    // chaque redessin reçoit donc déjà l'écran et la phase du tour : leurs régions peuvent se toucher (CA-8).
    void Animate(unsigned long nowMilliseconds) override
    {
        const bool phaseChanged = AdvanceBlink(nowMilliseconds);
        const bool secondChanged = AdvanceCountdown(nowMilliseconds);
        if (secondChanged)
            RedrawCountdown();
        if (phaseChanged)
            RedrawBlink();
    }

    // US-FW-011 CA-8 : la nouvelle valeur est montrée tout de suite, son décompte part du prochain tour. Ni l'écran ni la phase du clignotement ne changent.
    void AdjustCountdown(int remainingSeconds) override
    {
        std::optional<Countdown> *countdown = CountdownOfLastScreen();
        if (!countdown)
            return;
        const std::optional<Countdown> shown = *countdown;
        *countdown = shown ? shown->AdjustedTo(remainingSeconds) : Countdown{remainingSeconds, remainingSeconds};
        if (!shown || shown->Seconds() != (*countdown)->Seconds())
            RedrawCountdown();
    }

private:
    void StartBlinking()
    {
        blinks = true;
        blinkStartPending = true;
    }

    // CA-4 : 500 ms allumé, 500 ms éteint, sans fin ; la phase se calcule sur le temps écoulé (différence non signée, CA-1), donc un tour long saute une phase. Rend vrai si elle a changé.
    bool AdvanceBlink(unsigned long nowMilliseconds)
    {
        if (!blinks)
            return false;
        if (blinkStartPending)
        {
            blinkStart = nowMilliseconds;
            blinkStartPending = false;
        }
        const unsigned long elapsed = nowMilliseconds - blinkStart;
        const BlinkPhase phase = (elapsed / BlinkHalfPeriodMilliseconds) % 2 == 0 ? BlinkPhase::Lit : BlinkPhase::Off;
        const bool changed = phase != drawnPhase;
        drawnPhase = phase;
        return changed;
    }

    // Où le dernier écran porte son chrono, s'il décompte ; `nullptr` : c'est un écran qui n'en a jamais ou qui le montre figé (« Buzz envoyé », « X a buzzé »), dont le résultat d'une question à choix multiples.
    std::optional<Countdown> *CountdownOfLastScreen()
    {
        if (ZonesScreen *question = std::get_if<ZonesScreen>(&lastScreen))
            return &question->countdown;
        if (SpeedOpeningScreen *opening = std::get_if<SpeedOpeningScreen>(&lastScreen))
            return &opening->countdown;
        if (MarkedZonesScreen *answered = std::get_if<MarkedZonesScreen>(&lastScreen); answered && !answered->IsResult())
            return &answered->countdown;
        return nullptr;
    }

    // Le chrono de l'écran d'ouverture affiché, tenu à sa seconde courante ; vide si le dernier écran n'est pas une ouverture ou n'a pas de chrono.
    std::optional<Countdown> HeldCountdownOfTheOpening() const
    {
        const SpeedOpeningScreen *opening = std::get_if<SpeedOpeningScreen>(&lastScreen);
        if (!opening || !opening->countdown)
            return std::nullopt;
        return opening->countdown->Held();
    }

    std::optional<Countdown> ShownCountdown()
    {
        const std::optional<Countdown> *countdown = CountdownOfLastScreen();
        return countdown ? *countdown : std::nullopt;
    }

    // Le chrono de l'écran affiché, à l'heure du tour. Rend vrai si la seconde affichée a changé.
    bool AdvanceCountdown(unsigned long nowMilliseconds)
    {
        const std::optional<Countdown> shown = ShownCountdown();
        if (!shown)
            return false;
        const Countdown current = shown->At(nowMilliseconds);
        *CountdownOfLastScreen() = current;
        return current.Seconds() != shown->Seconds();
    }

    // La question à l'écran, avant ou après la réponse ; vide : c'est un autre écran, dont un résultat.
    std::optional<MarkedZonesScreen> ShownVote() const
    {
        if (const ZonesScreen *question = std::get_if<ZonesScreen>(&lastScreen))
            return MarkedZonesScreen{question->headerText, question->zoneTexts};
        if (const MarkedZonesScreen *answered = std::get_if<MarkedZonesScreen>(&lastScreen); answered && !answered->IsResult())
            return *answered;
        return std::nullopt;
    }

    // Ce que `next` change à l'écran affiché (US-FW-011 CA-12, US-FW-016 CA-8, décision #252). Seuls la marque du choix et l'en-tête se repeignent seuls : tout autre changement, ou un écran qui n'est pas la question,
    // demande l'écran entier. Le chrono n'est pas comparé : `next` poursuit celui de l'écran affiché. La marque est repeinte même si elle est déjà là : elle pouvait être éteinte, et l'affichage repart allumé (US-FW-016 CA-4).
    MarkedZonesRedraw RedrawFor(const TopBar &topBar, const MarkedZonesScreen &next) const
    {
        const std::optional<MarkedZonesScreen> shown = ShownVote();
        if (!shown || next.IsResult() || !(topBar == lastTopBar) || next.zoneTexts != shown->zoneTexts)
            return MarkedZonesRedraw::WholeScreen;
        if (shown->highlightedZone && shown->highlightedZone != next.highlightedZone)
            return MarkedZonesRedraw::WholeScreen; // une marque que `next` n'a plus resterait à l'écran
        return next.headerText == shown->headerText ? MarkedZonesRedraw::Mark : MarkedZonesRedraw::MarkAndHeader;
    }

    void RedrawBlink()
    {
        std::visit(Overloaded{[this](const MarkedZonesScreen &zones) { regionRedrawer.RedrawHighlightedZone(zones, drawnPhase); },
                              [this](const StatusBannerScreen &banner) { regionRedrawer.RedrawBanner(banner, drawnPhase); },
                              [this](const SpeedResultScreen &banner) { regionRedrawer.RedrawBanner(banner, drawnPhase); },
                              [](const auto &) {}},
                   lastScreen);
    }

    void RedrawCountdown()
    {
        std::visit(Overloaded{[this](const ZonesScreen &question) { regionRedrawer.RedrawCountdown(question); },
                              [this](const SpeedOpeningScreen &opening) { regionRedrawer.RedrawCountdown(opening); },
                              [this](const MarkedZonesScreen &answered) { regionRedrawer.RedrawCountdown(answered, drawnPhase); },
                              [](const auto &) {}},
                   lastScreen);
    }

    // Un écran de rapidité (ouverture, « À toi ! », « X a buzzé ») n'est atténué que par son titre retenu, dans la zone de 800 x 280 px (US-FW-015 CA-2, décision #115) :
    // ni bandeau, ni pied, ni ce que l'écran d'avant aurait atténué.
    void DimTitleOnly(const std::string &title)
    {
        dimmed = DimmedScreen{};
        dimmed.title = title;
    }

    // Tout écran transmis est retenu tel qu'il part, complété (US-FW-002 CA-10 : l'écran d'avant un appui est restitué à l'identique).
    // Un écran transmis met fin au clignotement de l'écran d'avant (US-FW-016 CA-4, CA-6) ; celui qui clignote le relance après coup (`StartBlinking`).
    void Forward(const TopBar &topBar, const ScreenModel &screenModel)
    {
        lastScreen = screenModel;
        lastTopBar = topBar;
        blinks = false;
        drawnPhase = BlinkPhase::Lit;
        screen.Display(topBar, screenModel);
    }
};

#endif
