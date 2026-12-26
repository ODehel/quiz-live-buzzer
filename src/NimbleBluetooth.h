#ifndef NIMBLE_BLUETOOTH_H
#define NIMBLE_BLUETOOTH_H

#include <NimBLEDevice.h>
#include <string>
#include "BluetoothRadio.h"
#include "BluetoothResultNotifier.h"
#include "ConfigurationMailbox.h"

// Le Bluetooth de l'appairage sur NimBLE-Arduino, périphérique seul (US-FW-024, « Contrat Bluetooth ») : annonce, `identity` à lire, `configuration` à écrire, `result` notifié.
// L'écriture arrive dans la tâche de NimBLE : elle est seulement déposée dans la boîte, que la tâche principale relève (CA-11).
// Chaque arrêt de la pile est définitif jusqu'au redémarrage (CA-2).
class NimbleBluetooth : public BluetoothRadio, public BluetoothResultNotifier, private NimBLECharacteristicCallbacks
{
private:
    ConfigurationMailbox &mailbox;
    // Nulle avant le démarrage et après l'arrêt : NimBLE détruit ses objets.
    NimBLECharacteristic *resultCharacteristic = nullptr;

    void onWrite(NimBLECharacteristic *characteristic, NimBLEConnInfo &connection) override;
    bool Advertise(const std::string &name, const std::string &identity);

public:
    explicit NimbleBluetooth(ConfigurationMailbox &mailbox);

    // À appeler après la dalle et son premier écran, et avant le Wi-Fi. Écrit le résultat et le tas interne libre sur le port série ; un échec n'arrête pas le démarrage.
    void Start(const std::string &name, const std::string &identity);
    // L'annonce arrêtée, la pile libérée, sa mémoire rendue au tas ; sur l'Advance, la veille du Wi-Fi est alors coupée.
    void TurnOff() override;
    void Notify(const std::string &result) override;
};

#endif
