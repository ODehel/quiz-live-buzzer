#ifndef BLUETOOTH_WINDOW_H
#define BLUETOOTH_WINDOW_H

#include "BluetoothRadio.h"

// La fenêtre d'appairage Bluetooth (US-FW-024 CA-2) : ouverte au démarrage, fermée au premier `auth_success`.
class BluetoothWindow
{
private:
    BluetoothRadio &radio;

public:
    explicit BluetoothWindow(BluetoothRadio &radio) : radio(radio)
    {
    }

    void OnAuthSuccess()
    {
        radio.TurnOff();
    }
};

#endif
