#ifndef SCREEN_MOCKS_H
#define SCREEN_MOCKS_H

#include <gmock/gmock.h>
#include <string>
#include "LastScreenReader.h"
#include "PlayerColor.h"
#include "RegionRedrawer.h"
#include "Screen.h"
#include "ScreenAnimator.h"
#include "TopBar.h"

// Le bandeau qu'un `auth_success` de ce compte produit (US-FW-009 CA-1 et CA-9) : le nom du compte et la couleur de ce compte (`PlayerColor`, prouvée par `test_player_color`).
inline TopBar TopBarOfAccount(const std::string &account)
{
    return TopBar::ForPlayer(account).WithPlayerColor(PlayerColor::ForAccount(account));
}

class MockScreen : public Screen
{
public:
    MOCK_METHOD(void, Display, (const TopBar &topBar, const ScreenModel &screenModel), (override));
};

class MockRegionRedrawer : public RegionRedrawer
{
public:
    MOCK_METHOD(void, RedrawHighlightedZone, (const MarkedZonesScreen &screenModel, BlinkPhase phase), (override));
    MOCK_METHOD(void, RedrawBanner, (const StatusBannerScreen &screenModel, BlinkPhase phase), (override));
    MOCK_METHOD(void, RedrawBanner, (const SpeedResultScreen &screenModel, BlinkPhase phase), (override));
};

class MockScreenAnimator : public ScreenAnimator
{
public:
    MOCK_METHOD(void, Animate, (unsigned long nowMilliseconds), (override));
};

// Le dernier écran affiché, que le test pose à la main (en production : `RetainingScreen`).
class FakeLastScreen : public LastScreenReader
{
private:
    ScreenModel last = ScreenUnchanged{};

public:
    void Set(const ScreenModel &screenModel)
    {
        last = screenModel;
    }

    const ScreenModel &LastScreen() const override
    {
        return last;
    }
};

#endif
