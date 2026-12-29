#ifndef STARTUP_MOCKS_H
#define STARTUP_MOCKS_H

#include <gmock/gmock.h>
#include "Clock.h"
#include "TokenFetcher.h"
#include "Sleeper.h"
#include "HttpPoster.h"
#include "PairingPoller.h"
#include "WifiWaiter.h"

class MockTokenFetcher : public TokenFetcher
{
public:
    MOCK_METHOD(LoginResult, Fetch, (), (override));
};

class MockHttpPoster : public HttpPoster
{
public:
    MOCK_METHOD(HttpResponse, PostJson, (const std::string &, const std::string &), (override));
};

class MockSleeper : public Sleeper
{
public:
    MOCK_METHOD(void, Sleep, (unsigned long), (override));
};
class MockClock : public Clock
{
public:
    MOCK_METHOD(unsigned long, NowMilliseconds, (), (override));
};

class MockWifiWaiter : public WifiWaiter
{
public:
    MOCK_METHOD(void, WaitUntilConnected, (), (override));
};

// Un Wi-Fi qui ne tombe jamais : pour les tests qui ne s'y intéressent pas.
class ConnectedWifi : public WifiWaiter
{
public:
    void WaitUntilConnected() override
    {
    }
};

class MockPairingPoller : public PairingPoller
{
public:
    MOCK_METHOD(void, Poll, (), (override));
};

#endif
