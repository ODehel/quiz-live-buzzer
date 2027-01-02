#ifndef REACTION_FAKES_H
#define REACTION_FAKES_H

#include <cstddef>
#include <vector>
#include "RandomSource.h"
#include "ReactionDisplay.h"
#include "Screen.h"

// Le hasard que le test impose ; il retient le nombre de choix qu'on lui a donné.
class FakeRandomSource : public RandomSource
{
public:
    size_t drawn = 0;
    size_t lastCount = 0;

    size_t Below(size_t count) override
    {
        lastCount = count;
        return drawn;
    }
};

// Les réactions dessinées ; sans images, aucune ne l'est.
class FakeReactionDisplay : public ReactionDisplay
{
public:
    bool hasImages = true;
    std::vector<TopBar> topBars;
    std::vector<Reaction> reactions;

    bool ShowReaction(const TopBar &topBar, const Reaction &reaction) override
    {
        if (!hasImages)
            return false;
        topBars.push_back(topBar);
        reactions.push_back(reaction);
        return true;
    }
};

// Les écrans posés sur la dalle, dans l'ordre.
class RecordingScreen : public Screen
{
public:
    std::vector<TopBar> topBars;
    std::vector<ScreenModel> screens;

    void Display(const TopBar &topBar, const ScreenModel &screenModel) override
    {
        topBars.push_back(topBar);
        screens.push_back(screenModel);
    }
};

#endif
