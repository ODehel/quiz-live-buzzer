#ifndef WIFI_WAITER_H
#define WIFI_WAITER_H

// Le port de l'attente du Wi-Fi : rend la main quand le Wi-Fi est là, tout de suite s'il l'est déjà.
class WifiWaiter
{
public:
    virtual ~WifiWaiter() = default;
    virtual void WaitUntilConnected() = 0;
};

#endif
