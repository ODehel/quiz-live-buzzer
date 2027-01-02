#ifndef LCD_RENDERER_H
#define LCD_RENDERER_H

#include <optional>
#include <string>
#include <variant>
#include "ArmedModeReader.h"
#include "BuzzedState.h"
#include "CountdownAdjuster.h"
#include "LinkStateDisplay.h"
#include "MessageRenderer.h"
#include "PhotoRequests.h"
#include "ReactionRequests.h"
#include "RetainedZonesEraser.h"
#include "Screen.h"
#include "ScreenPresenter.h"
#include "VisibleTopBar.h"

class LcdRenderer : public MessageRenderer, public LinkStateDisplay
{
private:
    Screen &screen;
    const ArmedModeReader &armedModeReader;
    VisibleTopBar &visibleTopBar;
    BuzzedState &buzzedState;
    RetainedZonesEraser &retainedZonesEraser;
    CountdownAdjuster &countdownAdjuster;
    ScreenPresenter presenter;
    // Le dernier écran d'ouverture rendu : le titre et le numéro de la question, que `buzz_unlocked` ne porte pas (US-FW-012 CA-7, CA-11).
    std::optional<SpeedOpeningScreen> retainedOpening;
    // L'en-tête (« Question N ») de la dernière question affichée, SPEED ou MCQ : `timer_end` ne porte aucun champ, « Trop tard » le reprend (US-FW-011 CA-9, US-FW-012 CA-12, décision #128 Q3).
    // Un seul champ pour les deux types : la dernière question affichée remplace l'autre, le numéro d'une question d'avant n'est jamais repris.
    std::string retainedQuestionHeader;
    // Le chargeur de la photo d'une question (US-FW-020 CA-3, CA-8) ; absent sur le Basic, dont l'écran n'affiche que l'attente.
    PhotoRequests *photoRequests = nullptr;
    // Le personnage du buzzer, qui réagit avant l'écran d'un résultat ou d'une élimination (US-FW-014).
    ReactionRequests *reactionRequests = nullptr;

public:
    LcdRenderer(Screen &screen, const ArmedModeReader &armedModeReader, VisibleTopBar &visibleTopBar, BuzzedState &buzzedState, RetainedZonesEraser &retainedZonesEraser,
                CountdownAdjuster &countdownAdjuster)
        : screen(screen), armedModeReader(armedModeReader), visibleTopBar(visibleTopBar), buzzedState(buzzedState), retainedZonesEraser(retainedZonesEraser),
          countdownAdjuster(countdownAdjuster)
    {
    }

    void UsePhotoRequests(PhotoRequests &requests)
    {
        photoRequests = &requests;
    }

    void UseReactionRequests(ReactionRequests &requests)
    {
        reactionRequests = &requests;
    }

    void Apply(const HubMessage &message) override
    {
        // Un buzzer invalidé pour la question garde son écran d'élimination : ni le message d'un autre joueur ni la réouverture ne le remplacent
        // (US-FW-012 CA-10, CA-17, décision #112). Le drapeau est lu avant le dispatch : `buzz_invalidated` lui-même est rendu normalement.
        if (armedModeReader.IsInvalidated() && (message.Type() == "buzz_locked" || message.Type() == "buzz_unlocked"))
            return;
        // Un `timer_tick` ne produit aucun écran (US-FW-011 CA-8, US-FW-012 CA-4) : il ne recale que le chrono de l'écran affiché.
        if (message.Type() == "timer_tick" && message.HasRemainingSeconds())
            countdownAdjuster.AdjustCountdown(message.RemainingSeconds());
        const TopBar topBar = presenter.TopBarFor(message, visibleTopBar.Current());
        visibleTopBar.Set(topBar);
        const ScreenModel screenModel = presenter.ScreenFor(message, ScreenContext{armedModeReader.IsArmed(), buzzedState.HasBuzzed(), retainedOpening, retainedQuestionHeader, topBar.account});
        if (std::holds_alternative<ScreenUnchanged>(screenModel))
            return;
        RequestTheReactionTo(message);
        screen.Display(topBar, screenModel);
        RequestOrCancelThePhotoFor(message);
        // Un message ignoré ne touche rien de ce qui suit, ni `buzz_unlocked` ; la réponse à un `auth_refresh` n'arrive pas jusqu'ici : `ConnectionEventHandler` la retient (US-FW-007 CA-6).
        if (const SpeedOpeningScreen *opening = std::get_if<SpeedOpeningScreen>(&screenModel))
            retainedOpening = *opening;
        RetainQuestionHeader(screenModel);
        ClearThePreviousQuestionFor(message.Type());
    }

    // La liaison coupée garde le dernier nom connu (US-FW-015 CA-1) ; le dernier écran atténué est ajouté par `RetainingScreen`.
    // La perte de la liaison vaut jusqu'au prochain `auth_success` (US-FW-009 CA-4) : les écrans qui changent entre-temps la gardent coupée.
    void ShowLinkLost() override
    {
        visibleTopBar.Set(visibleTopBar.Current().WithLinkCut());
        screen.Display(visibleTopBar.Current(), presenter.ScreenForConnectionLost());
        CancelThePhoto();
    }

private:
    // L'état « a buzzé » est lu à la réception (US-FW-014 CA-2, CA-5). Un message sans situation ne demande rien : son écran s'affiche d'emblée (CA-7).
    void RequestTheReactionTo(const HubMessage &message)
    {
        if (!reactionRequests)
            return;
        if (const std::optional<Situation> situation = presenter.SituationFor(message, buzzedState.HasBuzzed()))
            reactionRequests->ReactBeforeTheNextScreen(*situation);
    }

    // L'écran qui vient d'être affiché est l'attente d'une photo : son chargement est demandé ; tout autre écran l'annule, y compris celui d'un son (US-FW-020 CA-3, CA-8).
    void RequestOrCancelThePhotoFor(const HubMessage &message)
    {
        if (!photoRequests)
            return;
        if (message.Type() == "question_media" && message.Media() == "image")
            photoRequests->Request(message.Url());
        else
            photoRequests->Cancel();
    }

    void CancelThePhoto()
    {
        if (photoRequests)
            photoRequests->Cancel();
    }

    // L'`auth_success` d'une connexion ou d'une reconnexion efface la question retenue (US-FW-012 CA-7) ; `question_open` ne l'efface pas : il la remplace par l'écran qu'il rend.
    void ForgetTheRetainedQuestion()
    {
        retainedOpening.reset();
        retainedQuestionHeader.clear();
    }

    // Ce que remet à zéro un message rendu qui ouvre ou réinitialise une question : un déclencheur de plus est une ligne de `clearingMessages`.
    // Les effets s'appliquent toujours dans cet ordre : la question retenue, l'état « a buzzé », les propositions retenues.
    struct QuestionClearing
    {
        const char *messageType;
        bool forgetsTheRetainedQuestion;
        bool forgetsThatTheBuzzerBuzzed;
        bool erasesTheRetainedZones;
    };

    // `question_open` : le buzzer n'y a pas encore buzzé et les propositions retenues sont celles de la question d'avant ; il remplace la question retenue par l'écran qu'il rend.
    // `question_title` : le titre rendu d'une question MCQ efface les propositions de la question d'avant, pas l'état « a buzzé » ni la question retenue (US-FW-013 CA-6, décision #212).
    // `auth_success` : une connexion ou une reconnexion efface la question retenue et l'état (US-FW-012 CA-7, limite de la décision #26) et les propositions (US-FW-013 CA-6).
    // `game_abandoned` : la partie n'existe plus, rien de sa question ne reste (US-FW-019 CA-9).
    static constexpr QuestionClearing clearingMessages[] = {
        {"question_open", false, true, true},
        {"question_title", false, false, true},
        {"auth_success", true, true, true},
        {"game_abandoned", true, true, true},
    };

    void ClearThePreviousQuestionFor(const std::string &messageType)
    {
        for (const QuestionClearing &clearing : clearingMessages)
        {
            if (messageType != clearing.messageType)
                continue;
            if (clearing.forgetsTheRetainedQuestion)
                ForgetTheRetainedQuestion();
            if (clearing.forgetsThatTheBuzzerBuzzed)
                buzzedState.Reset();
            if (clearing.erasesTheRetainedZones)
                retainedZonesEraser.EraseRetainedZones();
            return;
        }
    }

    // L'écran d'une question (l'ouverture SPEED, le titre MCQ, les propositions) donne son en-tête ; tout autre écran ne touche pas l'en-tête retenu.
    void RetainQuestionHeader(const ScreenModel &screenModel)
    {
        if (const SpeedOpeningScreen *opening = std::get_if<SpeedOpeningScreen>(&screenModel))
            retainedQuestionHeader = opening->headerText;
        else if (const QuestionTitleScreen *title = std::get_if<QuestionTitleScreen>(&screenModel))
            retainedQuestionHeader = title->label;
        else if (const ZonesScreen *zones = std::get_if<ZonesScreen>(&screenModel))
            retainedQuestionHeader = zones->headerText;
    }
};

#endif
