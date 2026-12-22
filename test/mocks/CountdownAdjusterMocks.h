#ifndef COUNTDOWN_ADJUSTER_MOCKS_H
#define COUNTDOWN_ADJUSTER_MOCKS_H

#include <gmock/gmock.h>
#include "CountdownAdjuster.h"

class MockCountdownAdjuster : public CountdownAdjuster
{
public:
    MOCK_METHOD(void, AdjustCountdown, (int remainingSeconds), (override));
};

#endif
