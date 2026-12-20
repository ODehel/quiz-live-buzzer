#ifndef BLUETOOTH_RESULT_NOTIFIER_H
#define BLUETOOTH_RESULT_NOTIFIER_H

#include <string>

// La caractéristique `result` (NimBLE en production, US-FW-024 tranche 5) : notifie le JSON du résultat d'une écriture (CA-4, CA-5).
class BluetoothResultNotifier
{
public:
    virtual ~BluetoothResultNotifier() = default;
    virtual void Notify(const std::string &result) = 0;
};

#endif
