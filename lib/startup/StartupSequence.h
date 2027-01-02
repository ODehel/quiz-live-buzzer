#ifndef STARTUP_SEQUENCE_H
#define STARTUP_SEQUENCE_H

#include "ConnectionOpener.h"
#include "HeartbeatSettings.h"
#include "LoginOutcomeDisplay.h"
#include "LoginResult.h"
#include "TokenAcquisition.h"
#include "TokenUpdater.h"

enum class StartupOutcome
{
    Started,
    Halted
};

// La séquence de `setup()` une fois le Wi-Fi connecté (US-FW-005) : login, écran de refus ou ouverture du WebSocket.
// Un login refusé (`401`) ou rejeté (`400`) arrête le démarrage jusqu'au redémarrage : le WebSocket n'est pas ouvert et `IsHalted()` reste vrai.
class StartupSequence
{
private:
    // US-FW-006 CA-12 : un hub muet (PC en veille ou débranché) est coupé environ 21 s après le début du silence : un ping toutes les 15 s, deux pongs manqués de 3 s chacun.
    static constexpr unsigned long PingIntervalMilliseconds = 15000;
    static constexpr unsigned long PongTimeoutMilliseconds = 3000;
    static constexpr unsigned int MissedPongsBeforeDisconnect = 2;
    static constexpr HeartbeatSettings Heartbeat{PingIntervalMilliseconds, PongTimeoutMilliseconds, MissedPongsBeforeDisconnect};

    TokenAcquisition &tokenAcquisition;
    LoginOutcomeDisplay &loginOutcomeDisplay;
    TokenUpdater &tokenUpdater;
    ConnectionOpener &connectionOpener;
    const unsigned long reconnectIntervalMilliseconds;
    bool halted = false;

public:
    StartupSequence(TokenAcquisition &tokenAcquisition, LoginOutcomeDisplay &loginOutcomeDisplay, TokenUpdater &tokenUpdater, ConnectionOpener &connectionOpener, unsigned long reconnectIntervalMilliseconds)
        : tokenAcquisition(tokenAcquisition), loginOutcomeDisplay(loginOutcomeDisplay), tokenUpdater(tokenUpdater), connectionOpener(connectionOpener), reconnectIntervalMilliseconds(reconnectIntervalMilliseconds)
    {
    }

    StartupOutcome Run()
    {
        LoginResult login = tokenAcquisition.Acquire();
        loginOutcomeDisplay.Show(login);
        if (StopsTheLogin(login))
        {
            halted = true;
            return StartupOutcome::Halted;
        }
        tokenUpdater.UpdateToken(login.token);
        connectionOpener.SetReconnectInterval(reconnectIntervalMilliseconds);
        connectionOpener.SetHeartbeat(Heartbeat);
        connectionOpener.Open();
        return StartupOutcome::Started;
    }

    bool IsHalted() const
    {
        return halted;
    }
};

#endif
