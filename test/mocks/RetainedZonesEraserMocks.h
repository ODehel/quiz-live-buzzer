#ifndef RETAINED_ZONES_ERASER_MOCKS_H
#define RETAINED_ZONES_ERASER_MOCKS_H

#include <gmock/gmock.h>
#include "RetainedZonesEraser.h"

class MockRetainedZonesEraser : public RetainedZonesEraser
{
public:
    MOCK_METHOD(void, EraseRetainedZones, (), (override));
};

#endif
