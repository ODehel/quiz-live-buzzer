#include "NimbleBluetooth.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_bt.h>
#include <esp_heap_caps.h>
#if __has_include(<esp32-hal-alloc-ble-mem.h>)
// Arduino 3.3.9 rend la mémoire du Bluetooth au tas avant `setup()`, sauf si une bibliothèque s'annonce par cet en-tête : NimBLE-Arduino 2.6.1 ne le fait pas,
// et le contrôleur ne démarrerait plus. Arduino 2.0.17 n'a pas cet en-tête et garde cette mémoire de lui-même sur l'ESP32-S3.
#include <esp32-hal-alloc-ble-mem.h>
#endif

namespace
{
    constexpr const char *ServiceUuid = "17ace2bd-4c65-40e8-a56d-1dd6de2d238e";
    constexpr const char *IdentityUuid = "32978cd4-0cb9-4943-a2ae-befb29ef4546";
    constexpr const char *ConfigurationUuid = "7417d50b-571b-4fe2-bf14-79ebb731c87c";
    constexpr const char *ResultUuid = "197ff8e6-fb4e-408b-b87c-1b15e1fa4266";
    // La taille maximale d'un attribut Bluetooth : au-delà d'un paquet, le navigateur passe par l'écriture longue, que NimBLE rassemble avant `onWrite`.
    constexpr uint16_t ConfigurationMaxBytes = 512;

    unsigned FreeInternalHeap()
    {
        return static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    }
}

NimbleBluetooth::NimbleBluetooth(ConfigurationMailbox &mailbox) : mailbox(mailbox)
{
}

void NimbleBluetooth::onWrite(NimBLECharacteristic *characteristic, NimBLEConnInfo &)
{
    const NimBLEAttValue value = characteristic->getValue();
    mailbox.Deposit(std::string(reinterpret_cast<const char *>(value.data()), value.length()));
}

bool NimbleBluetooth::Advertise(const std::string &name, const std::string &identity)
{
    if (!NimBLEDevice::init(name))
        return false;
    NimBLEServer *server = NimBLEDevice::createServer();
    server->advertiseOnDisconnect(true); // l'annonce reprend après chaque connexion (CA-1)
    NimBLEService *service = server->createService(ServiceUuid);
    service->createCharacteristic(IdentityUuid, NIMBLE_PROPERTY::READ)->setValue(identity);
    service->createCharacteristic(ConfigurationUuid, NIMBLE_PROPERTY::WRITE, ConfigurationMaxBytes)->setCallbacks(this);
    resultCharacteristic = service->createCharacteristic(ResultUuid, NIMBLE_PROPERTY::NOTIFY);

    // L'annonce : drapeaux (3 octets) et UUID du service (18 octets), 21 sur 31 ; le nom (16 octets) ne tient plus, il est dans la réponse au scan.
    NimBLEAdvertisementData advertisement;
    advertisement.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
    advertisement.setCompleteServices(NimBLEUUID(ServiceUuid));
    NimBLEAdvertisementData scanResponse;
    scanResponse.setName(name);
    NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();
    return advertising->setAdvertisementData(advertisement) && advertising->setScanResponseData(scanResponse) && advertising->start();
}

void NimbleBluetooth::Start(const std::string &name, const std::string &identity)
{
    const unsigned heapBefore = FreeInternalHeap();
    if (Advertise(name, identity))
        Serial.printf("Bluetooth: advertising %s.\n", name.c_str());
    else
        Serial.println("Bluetooth: did not start.");
    Serial.printf("Free internal heap: before Bluetooth %u, with Bluetooth %u.\n", heapBefore, FreeInternalHeap());
}

void NimbleBluetooth::TurnOff()
{
    resultCharacteristic = nullptr;
    if (NimBLEServer *server = NimBLEDevice::getServer())
        server->advertiseOnDisconnect(false); // l'arrêt coupe une connexion en cours : elle ne relance pas l'annonce
    NimBLEDevice::deinit(true);
    if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_IDLE)
    {
        Serial.println("Bluetooth: did not stop.");
        return;
    }
    // Ce qu'Arduino rend au tas avant `setup()` quand le Bluetooth ne sert pas : plus rien ne l'utilise d'ici au redémarrage.
    esp_bt_controller_mem_release(ESP_BT_MODE_BTDM);
#ifdef BOARD_CROWPANEL_ADVANCE
    // La veille du Wi-Fi, active par défaut, retarde les paquets : ni le son en flux ni les appuis ne l'attendent (décision #253). Seulement ici : sans elle, l'ESP-IDF s'arrête (`abort`) tant que le Bluetooth est allumé.
    WiFi.setSleep(false);
#endif
    Serial.println("Bluetooth: off.");
    Serial.printf("Free internal heap: after Bluetooth %u.\n", FreeInternalHeap());
}

void NimbleBluetooth::Notify(const std::string &result)
{
    if (resultCharacteristic)
        resultCharacteristic->notify(result);
}
