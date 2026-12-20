#ifndef BLUETOOTH_RADIO_H
#define BLUETOOTH_RADIO_H

// Le Bluetooth du buzzer (NimBLE en production, US-FW-024 tranche 5) : arrêter l'annonce et libérer la pile jusqu'au prochain démarrage (CA-2).
class BluetoothRadio
{
public:
    virtual ~BluetoothRadio() = default;
    virtual void TurnOff() = 0;
};

#endif
