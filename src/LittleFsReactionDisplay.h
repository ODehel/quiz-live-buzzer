#ifndef LITTLEFS_REACTION_DISPLAY_H
#define LITTLEFS_REACTION_DISPLAY_H

#include "GfxScreen.h"
#include "ReactionDisplay.h"

// Les réactions du personnage sur l'Advance (US-FW-014 CA-7, CA-11) : l'image est lue dans la partition `spiffs`, montée par `LittleFsSoundFiles`, puis dessinée par `GfxScreen`.
// Une ligne sur le port série par réaction : la durée de la lecture et du dessin, qui occupent `loop()`, ou l'image qui n'a pas pu être dessinée.
class LittleFsReactionDisplay : public ReactionDisplay
{
private:
    GfxScreen &gfxScreen;

    bool Draw(const TopBar &topBar, const Reaction &reaction);

public:
    explicit LittleFsReactionDisplay(GfxScreen &gfxScreen) : gfxScreen(gfxScreen)
    {
    }

    bool ShowReaction(const TopBar &topBar, const Reaction &reaction) override;
};

#endif
