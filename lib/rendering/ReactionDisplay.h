#ifndef REACTION_DISPLAY_H
#define REACTION_DISPLAY_H

#include "Reaction.h"
#include "TopBar.h"

// Le dessin d'une réaction sur tout l'écran, sous le bandeau du haut (US-FW-014 CA-11).
class ReactionDisplay
{
public:
    virtual ~ReactionDisplay() = default;

    // Faux si l'image manque ou ne se décode pas : rien n'est alors dessiné (CA-7).
    virtual bool ShowReaction(const TopBar &topBar, const Reaction &reaction) = 0;
};

// Une carte sans images, le Basic (US-FW-014 CA-12) : aucune réaction.
class NoReactionDisplay : public ReactionDisplay
{
public:
    bool ShowReaction(const TopBar &, const Reaction &) override
    {
        return false;
    }
};

#endif
