#ifndef CONNECTION_MOCKS_H
#define CONNECTION_MOCKS_H

#include <gmock/gmock.h>
#include <string>
#include "AuthSuccessListener.h"
#include "PayloadSocketWriter.h"
#include "ConnectionCloser.h"
#include "OutOfGameDisplay.h"
#include "LinkStateDisplay.h"

class MockPayloadSocketWriter : public PayloadSocketWriter
{
public:
    MOCK_METHOD(void, Write, (const std::string&), (override));
};

class MockConnectionCloser : public ConnectionCloser
{
public:
    MOCK_METHOD(void, Close, (), (override));
};

class MockOutOfGameDisplay : public OutOfGameDisplay
{
public:
    MOCK_METHOD(void, ShowOutOfGame, (), (override));
};

class MockLinkStateDisplay : public LinkStateDisplay
{
public:
    MOCK_METHOD(void, ShowLinkLost, (int), (override));
};

class MockAuthSuccessListener : public AuthSuccessListener
{
public:
    MOCK_METHOD(void, OnAuthSuccess, (), (override));
};

#endif
