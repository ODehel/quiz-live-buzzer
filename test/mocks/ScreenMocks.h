#ifndef SCREEN_MOCKS_H
#define SCREEN_MOCKS_H

#include <gmock/gmock.h>
#include "LastScreenReader.h"
#include "PhotoRequests.h"
#include "RegionRedrawer.h"
#include "Screen.h"
#include "ScreenAnimator.h"

class MockScreen : public Screen
{
public:
    MOCK_METHOD(void, Display, (const TopBar &topBar, const ScreenModel &screenModel), (override));
};

class MockRegionRedrawer : public RegionRedrawer
{
public:
    MOCK_METHOD(void, RedrawHighlightedZone, (const MarkedZonesScreen &screenModel, BlinkPhase phase), (override));
    MOCK_METHOD(void, RedrawCountdown, (const ZonesScreen &screenModel), (override));
    MOCK_METHOD(void, RedrawCountdown, (const MarkedZonesScreen &screenModel, BlinkPhase phase), (override));
    MOCK_METHOD(void, RedrawCountdown, (const SpeedOpeningScreen &screenModel), (override));
    MOCK_METHOD(void, RedrawBanner, (const StatusBannerScreen &screenModel, BlinkPhase phase), (override));
    MOCK_METHOD(void, RedrawBanner, (const SpeedResultScreen &screenModel, BlinkPhase phase), (override));
};

class MockScreenAnimator : public ScreenAnimator
{
public:
    MOCK_METHOD(void, Animate, (unsigned long nowMilliseconds), (override));
};

class MockPhotoRequests : public PhotoRequests
{
public:
    MOCK_METHOD(void, Request, (const std::string &url), (override));
    MOCK_METHOD(void, Cancel, (), (override));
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
