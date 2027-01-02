#ifndef SCREEN_PRESENTER_H
#define SCREEN_PRESENTER_H

#include <cstddef>
#include <optional>
#include <string>
#include "DisplayState.h"
#include "HubMessage.h"
#include "Palette.h"
#include "ScreenModel.h"
#include "TopBar.h"

// Ce que le renderer sait déjà quand un message arrive, et que `ScreenFor` lit pour choisir l'écran.
struct ScreenContext
{
    // Le buzzer est armé pour la question en cours : il ignore alors `buzz_unlocked`, `question_choices` et `intermediate_ranking` (US-FW-002 CA-2, US-FW-017 CA-5) et `timer_end` le met à « Trop tard ».
    bool questionArmed;
    // L'état « ce buzzer a buzzé » (US-FW-012 CA-7), que lit le texte d'un résultat SPEED (US-FW-013 CA-8, CA-9).
    bool buzzerBuzzed;
    // L'écran d'ouverture du dernier `question_open` rendu, que `buzz_unlocked` (qui ne porte ni titre ni numéro) fait revenir (US-FW-012 CA-7, CA-11).
    std::optional<SpeedOpeningScreen> retainedOpening;
    // L'en-tête de la dernière question affichée (« Question N »), que `timer_end` (qui ne porte aucun champ) reprend ; vide : « Question » seul (US-FW-011 CA-9, US-FW-012 CA-12).
    std::string retainedQuestionHeader;
    // L'`username` de la dernière `auth_success` (le compte retenu par le bandeau du haut, `TopBar::account`), avec lequel `intermediate_ranking` reconnaît la ligne de ce buzzer (US-FW-017 CA-4) ; vide : aucun retenu.
    std::string buzzerUsername;
};

class ScreenPresenter
{
private:
    DisplayState displayState;

public:
    ScreenModel ScreenFor(const HubMessage &message, const ScreenContext &context) const
    {
        if (message.Type() == "timer_end")
            return context.questionArmed ? ScreenModel{TimeUpScreen{displayState.TimeUpHeader(context.retainedQuestionHeader)}} : ScreenModel{ScreenUnchanged{}};
        // Un buzzer déjà armé ignore `buzz_unlocked` en entier (US-FW-002 CA-2) : l'écran ne bouge pas. `question_open`, lui, remet le buzzer à zéro : il est toujours rendu (US-FW-012 CA-13, décision #101).
        if (context.questionArmed && message.Type() == "buzz_unlocked")
            return ScreenUnchanged{};
        if (message.Type() == "question_open")
            return OpeningScreenFor(message);
        // Sans titre retenu (connexion tardive) : l'écran d'ouverture d'un `question_open` sans numéro ni titre.
        if (message.Type() == "buzz_unlocked")
            return ReopenedOpening(message, context.retainedOpening);
        // Le bandeau d'état de la rapidité (US-FW-012 CA-8 et CA-9) : le titre retenu de l'écran d'ouverture y reste ; « À toi ! » a un pied, « X a buzzé » n'en a pas.
        if (message.Type() == "buzz_accepted")
            return StatusBannerScreen{"", displayState.YourTurnText(), RetainedTitle(context.retainedOpening), displayState.AnswerAloudFooter(), HeldCountdownOf(message, context.retainedOpening)};
        if (message.Type() == "buzz_locked")
            return displayState.HasWhoBuzzed(message)
                       ? ScreenModel{StatusBannerScreen{displayState.WhoBuzzed(message), displayState.BuzzedSuffix(), RetainedTitle(context.retainedOpening), "", HeldCountdownOf(message, context.retainedOpening)}}
                       : ScreenModel{ScreenUnchanged{}};
        if (message.Type() == "question_title")
            return displayState.HasQuestionTitle(message) ? ScreenModel{QuestionTitleScreen{displayState.QuestionTitleLabelFor(message), message.Title()}} : ScreenModel{ScreenUnchanged{}};
        // Le son d'une question : l'écran « Écoute bien ! » sous un buzzer Inerte ; armé, le message est ignoré en entier (US-FW-020 CA-2, CA-4).
        // La photo : l'attente « Question N » d'une ligne, dans les mêmes conditions (CA-3, CA-4) ; la photo la remplace une fois chargée.
        if (message.Type() == "question_media")
        {
            if (context.questionArmed)
                return ScreenUnchanged{};
            if (displayState.HasQuestionSound(message))
                return WaitingScreen{displayState.ListenTitle(), displayState.QuestionHeaderFor(message), WaitingSymbol::Kind::Speaker};
            if (displayState.HasQuestionImage(message))
                return TextScreen{displayState.QuestionHeaderFor(message)};
            return ScreenUnchanged{};
        }
        // D4 et D3 : un titre et un sous-titre autour d'un symbole, quel que soit l'état armé (US-FW-010 CA-5, US-FW-019 CA-1).
        // `game_abandoned` ramène la même attente D4, buzzer Inerte ou armé : la partie n'existe plus (US-FW-019 CA-9).
        if (message.Type() == "auth_success" || message.Type() == "game_abandoned")
            return WaitingScreen{displayState.WaitingForGameMasterTitle(), displayState.WaitingForGameMasterSubtitle(), WaitingSymbol::Kind::Clock};
        if (message.Type() == "game_resumed")
            return WaitingScreen{displayState.GameResumedTitle(), displayState.GameResumedSubtitle(), WaitingSymbol::Kind::Play};
        if (message.Type() == "game_started" && message.HasQuizName() && message.HasQuestionCount())
            return GameIntroScreen{message.QuizName(), displayState.QuestionCountLabel(message.QuestionCount())};
        if (message.Type() == "game_completed" && message.HasRanking())
            return PodiumFor(message, context.buzzerUsername);
        // Un buzzer armé ignore `intermediate_ranking` en entier (US-FW-017 CA-5) ; un buzzer Inerte, y compris après sa réponse, son buzz ou invalidé, en remplace son écran (CA-2).
        if (message.Type() == "intermediate_ranking" && message.HasRanking())
            return context.questionArmed ? ScreenModel{ScreenUnchanged{}} : RankingFor(message, context.buzzerUsername);
        // Le résultat d'une question de rapidité : le bandeau d'état, le libellé et la réponse attendue (US-FW-013 CA-7 à CA-9, CA-11) ; l'état « a buzzé » ne sert qu'à un `correct` faux.
        if (displayState.IsSpeedResult(message))
            return SpeedResultScreen{displayState.SpeedResultBannerFor(message, context.buzzerBuzzed), displayState.AnswerLabel(), message.CorrectAnswer(), displayState.SpeedVerdictFor(message, context.buzzerBuzzed)};
        const std::vector<std::string> zones = displayState.ZoneTextsFor(message);
        // Un buzzer déjà armé ignore `question_choices` (US-FW-002 CA-2) : ses zones ne seraient pas actives, l'écran ne bouge pas (US-FW-011 CA-6).
        if (!zones.empty())
            return context.questionArmed ? ScreenModel{ScreenUnchanged{}} : ScreenModel{ZonesScreen{zones, displayState.QuestionHeaderFor(message), displayState.CountdownFor(message)}};
        const ColoredText text = displayState.LcdTextFor(message);
        // L'accusé garde les zones sous un en-tête qui porte son texte (US-FW-011 CA-12).
        if (displayState.KeepsZonesFor(message))
            return MarkedZonesScreen{text};
        // Le résultat MCQ garde la mise en page de la question : l'en-tête sur une ligne, la bonne réponse en évidence, la zone du joueur (juste ou fausse) à son cadre et à son étiquette (US-FW-013 CA-2 à CA-5) ;
        // `RetainingScreen` y met les propositions, ou en fait son texte en deux lignes plein écran s'il n'en retient aucune (CA-6).
        const int highlightedZone = displayState.HighlightedZoneFor(message);
        if (highlightedZone != DisplayState::NoZone)
            return MarkedZonesScreen{displayState.McqResultHeaderFor(message), {}, static_cast<size_t>(highlightedZone), ZoneOrNone(displayState.PlayerZoneFor(message)), text};
        if (text.empty())
            return ScreenUnchanged{};
        return TextScreen{text};
    }

    // La situation que le personnage du buzzer joue avant l'écran de ce message (US-FW-014 CA-1, CA-2, CA-4) ; vide : aucune réaction.
    std::optional<Situation> SituationFor(const HubMessage &message, bool buzzerBuzzed) const
    {
        return displayState.SituationFor(message, buzzerBuzzed);
    }

    // Le bandeau du haut de l'écran que ce message produit (US-FW-009 CA-1 à CA-3 et CA-9) : un `auth_success` crée celui du compte de son `username` (`TopBar::ForAccount`), en gardant le nom du joueur quand ce compte est celui du bandeau visible (reconnexion) ;
    // `game_started` et `game_resumed` y mettent le nom du joueur, ou y remettent le compte quand le buzzer n'a pas de joueur ; tout autre message garde le bandeau visible, même nom, même liaison, même couleur.
    TopBar TopBarFor(const HubMessage &message, const TopBar &visibleTopBar) const
    {
        if (message.Type() == "auth_success")
        {
            const TopBar received = TopBar::ForAccount(message.Username());
            const bool sameAccount = !received.account.empty() && received.account == visibleTopBar.account;
            return sameAccount ? received.WithPlayerName(visibleTopBar.playerName) : received;
        }
        if (message.Type() == "game_started" || message.Type() == "game_resumed")
            return visibleTopBar.WithPlayerName(message.HasParticipantName() ? message.ParticipantName() : visibleTopBar.account);
        return visibleTopBar;
    }

    // Le bandeau de l'init : visible dès la mise sous tension, nom vide, liaison « coupée » (US-FW-010 CA-1, US-FW-009 CA-3 et CA-4).
    TopBar TopBarForInit() const
    {
        return TopBar::ForPlayer("").WithLinkCut();
    }

    ScreenModel ScreenForBuzzSent() const
    {
        return BuzzSentScreen{displayState.BuzzSentHeaderText(), displayState.WaitingForConfirmationText()};
    }

    ScreenModel ScreenForInit() const
    {
        return TextScreen{displayState.LcdTextForInit()};
    }

    ScreenModel ScreenForLoginRefused() const
    {
        return LoginRefusedScreen{displayState.LoginRefusedTitle(), displayState.LoginRefusedCause(), displayState.LoginRefusedWayOut()};
    }

    ScreenModel ScreenForPairing(const std::string &buzzerName) const
    {
        return PairingScreen{displayState.PairingTitle(), buzzerName, displayState.PairingInstruction()};
    }

    // Le bandeau de coupure ; le dernier écran à atténuer est ajouté par `RetainingScreen`.
    ScreenModel ScreenForConnectionLost() const
    {
        return ConnectionLostScreen{displayState.ConnectionLostTitle(), displayState.ConnectionLostStatus()};
    }

    ScreenModel ScreenForTappedAnswer(char letter) const
    {
        const int zone = displayState.ZoneIndexForAnswer(letter);
        if (zone == DisplayState::NoZone)
            return ScreenUnchanged{};
        return MarkedZonesScreen{"", {}, static_cast<size_t>(zone), std::nullopt, "", true}; // le choix du joueur (US-FW-011 CA-10), pas la bonne réponse
    }

private:
    static std::optional<size_t> ZoneOrNone(int zone)
    {
        if (zone == DisplayState::NoZone)
            return std::nullopt;
        return static_cast<size_t>(zone);
    }

    // Sans titre retenu (connexion tardive) : une zone du titre vide.
    static std::string RetainedTitle(const std::optional<SpeedOpeningScreen> &retainedOpening)
    {
        return retainedOpening ? retainedOpening->title : "";
    }

    SpeedOpeningScreen OpeningScreenFor(const HubMessage &questionOpen) const
    {
        return SpeedOpeningScreen{displayState.QuestionHeaderFor(questionOpen), questionOpen.Title(), displayState.OpeningFooter(), displayState.CountdownFor(questionOpen)};
    }

    // Le temps total de la question retenue, que l'anneau plein représente ; sans chrono retenu, le temps restant lui-même (anneau plein).
    static int TotalSecondsOf(const std::optional<SpeedOpeningScreen> &retainedOpening, int remainingSeconds)
    {
        return retainedOpening && retainedOpening->countdown ? retainedOpening->countdown->TotalSeconds() : remainingSeconds;
    }

    // `buzz_unlocked` (US-FW-012 CA-11, CA-3) : l'écran d'ouverture retenu, son chrono reparti de `remaining_seconds` ; le chrono retenu, lui, a continué de décompter dans un modèle que personne n'avance,
    // il ne dit plus rien : sans `remaining_seconds`, l'écran revient sans chrono. Sans ouverture retenue (connexion tardive) : un `question_open` sans numéro ni titre.
    SpeedOpeningScreen ReopenedOpening(const HubMessage &buzzUnlocked, const std::optional<SpeedOpeningScreen> &retainedOpening) const
    {
        SpeedOpeningScreen opening = retainedOpening ? *retainedOpening : OpeningScreenFor(HubMessage{"question_open"});
        opening.countdown = buzzUnlocked.HasRemainingSeconds() ? std::optional<Countdown>{Countdown{buzzUnlocked.RemainingSeconds(), TotalSecondsOf(retainedOpening, buzzUnlocked.RemainingSeconds())}} : std::nullopt;
        return opening;
    }

    // Le temps de « À toi ! » et de « X a buzzé » (US-FW-012 CA-8 et CA-9) : `remaining_seconds` du `buzz_accepted` ou du `buzz_locked`, que personne ne fait décompter (le hub a suspendu son minuteur au buzz) ;
    // sans lui (ancien hub), pas de temps.
    static std::optional<Countdown> HeldCountdownOf(const HubMessage &buzzMessage, const std::optional<SpeedOpeningScreen> &retainedOpening)
    {
        if (!buzzMessage.HasRemainingSeconds())
            return std::nullopt;
        return Countdown{buzzMessage.RemainingSeconds(), TotalSecondsOf(retainedOpening, buzzMessage.RemainingSeconds())};
    }

    static RankingRow RowOf(const RankingLine &line)
    {
        return {line.rank, line.participantName, line.cumulativeScore};
    }

    // Les trois premières lignes reçues au plus, dans l'ordre du hub : le podium et le classement intermédiaire.
    static std::vector<RankingRow> FirstRows(const std::vector<RankingLine> &ranking)
    {
        std::vector<RankingRow> rows;
        for (size_t i = 0; i < ranking.size() && i < Palette::PlaceCount; ++i)
            rows.push_back(RowOf(ranking[i]));
        return rows;
    }

    // Le buzzer est reconnu par l'égalité exacte de son `username` avec le `buzzer_username` d'une ligne : seules les lignes sous les trois premières comptent, une ligne du podium n'en ajoute pas (US-FW-017 CA-4, US-FW-018 CA-2).
    static std::optional<RankingRow> RowBelowThePodiumOf(const std::vector<RankingLine> &ranking, const std::string &buzzerUsername)
    {
        for (size_t i = Palette::PlaceCount; i < ranking.size(); ++i)
            if (ranking[i].buzzerUsername == buzzerUsername)
                return RowOf(ranking[i]);
        return std::nullopt;
    }

    ScreenModel RankingFor(const HubMessage &message, const std::string &buzzerUsername) const
    {
        return RankingScreen{displayState.RankingTitle(), FirstRows(message.Ranking()), RowBelowThePodiumOf(message.Ranking(), buzzerUsername)};
    }

    ScreenModel PodiumFor(const HubMessage &message, const std::string &buzzerUsername) const
    {
        return PodiumScreen{displayState.PodiumTitle(), FirstRows(message.Ranking()), RowBelowThePodiumOf(message.Ranking(), buzzerUsername)};
    }
};

#endif
