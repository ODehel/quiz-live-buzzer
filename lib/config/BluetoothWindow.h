#ifndef BLUETOOTH_WINDOW_H
#define BLUETOOTH_WINDOW_H

#include "AuthSuccessListener.h"
#include "BluetoothRadio.h"

// La fenêtre d'appairage Bluetooth (US-FW-024 CA-2) : ouverte au démarrage, fermée au premier `auth_success` depuis le démarrage, jamais rouverte.
// Seul `auth_success` la ferme : un `401` ou un `400` au login (US-FW-005 CA-5) la laisse ouverte.
class BluetoothWindow : public AuthSuccessListener
{
private:
    BluetoothRadio &radio;
    bool isClosed = false;

public:
    explicit BluetoothWindow(BluetoothRadio &radio) : radio(radio)
    {
    }

    void OnAuthSuccess() override
    {
        if (isClosed)
            return;
        radio.TurnOff();
        isClosed = true;
    }
};

#endif
