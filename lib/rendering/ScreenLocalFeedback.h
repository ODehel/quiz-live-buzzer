#ifndef SCREEN_LOCAL_FEEDBACK_H
#define SCREEN_LOCAL_FEEDBACK_H

#include <variant>
#include "BuzzedState.h"
#include "LastScreenReader.h"
#include "LocalFeedback.h"
#include "Screen.h"
#include "ScreenPresenter.h"
#include "VisibleTopBar.h"

class ScreenLocalFeedback : public LocalFeedback
{
private:
    Screen &screen;
    const VisibleTopBar &visibleTopBar;
    const LastScreenReader &lastScreenReader;
    BuzzedState &buzzedState;
    ScreenPresenter presenter;
    ScreenModel screenBeforePress = ScreenUnchanged{};
    BuzzedState buzzedStateBeforePress;

public:
    ScreenLocalFeedback(Screen &screen, const VisibleTopBar &visibleTopBar, const LastScreenReader &lastScreenReader, BuzzedState &buzzedState)
        : screen(screen), visibleTopBar(visibleTopBar), lastScreenReader(lastScreenReader), buzzedState(buzzedState)
    {
    }

    void AcknowledgeAnswer(char value) override
    {
        buzzedStateBeforePress = buzzedState;
        screenBeforePress = lastScreenReader.LastScreen();
        const ScreenModel screenModel = presenter.ScreenForTappedAnswer(value);
        if (!std::holds_alternative<ScreenUnchanged>(screenModel))
            screen.Display(visibleTopBar.Current(), screenModel);
    }

    void AcknowledgeBuzz() override
    {
        buzzedStateBeforePress = buzzedState;
        buzzedState.MarkBuzzed();
        screenBeforePress = lastScreenReader.LastScreen();
        screen.Display(visibleTopBar.Current(), presenter.ScreenForBuzzSent());
    }

    // L'écran qu'avait le joueur au moment de l'appui, relevé avant le feedback (US-FW-002 CA-10, US-FW-003 CA-11) : pour une question à choix multiples,
    // les propositions redeviennent tactiles (`TappableZonesScreen`) et aucune zone n'est choisie (`RetainingScreen`).
    // L'état « a buzzé » revient lui aussi à celui d'avant l'appui, pas à faux : un buzz parti plus tôt dans la question compte toujours (US-FW-003 CA-11, décision #281).
    void RestoreScreenBeforePress() override
    {
        buzzedState = buzzedStateBeforePress;
        screen.Display(visibleTopBar.Current(), screenBeforePress);
    }
};

#endif
