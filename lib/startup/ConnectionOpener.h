#ifndef CONNECTION_OPENER_H
#define CONNECTION_OPENER_H

#include "HeartbeatSettings.h"

// Ouvre le WebSocket vers le hub. L'intervalle de reconnexion et le ping se règlent avant l'ouverture, comme avec la bibliothèque.
class ConnectionOpener
{
public:
    virtual ~ConnectionOpener() = default;
    virtual void SetReconnectInterval(unsigned long milliseconds) = 0;
    virtual void SetHeartbeat(const HeartbeatSettings &settings) = 0;
    virtual void Open() = 0;
};

#endif
