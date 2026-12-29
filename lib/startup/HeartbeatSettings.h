#ifndef HEARTBEAT_SETTINGS_H
#define HEARTBEAT_SETTINGS_H

// Le ping que le buzzer envoie au hub pour découvrir qu'il se tait (US-FW-006 CA-12) : un hub en veille ou débranché ne ferme pas la connexion TCP.
struct HeartbeatSettings
{
    unsigned long pingIntervalMilliseconds;
    unsigned long pongTimeoutMilliseconds;
    unsigned int missedPongsBeforeDisconnect;
};

#endif
