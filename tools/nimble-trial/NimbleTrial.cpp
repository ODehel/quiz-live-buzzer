// Essai de flash et contrôle à la main de NimBLE-Arduino 1.4.x (US-FW-024 tranche 1, décision #242).
// Compilé par l'env `esp32-nimble-trial` seulement, avec tout `src/` : le firmware joué tourne tel quel, sans une ligne changée.
// Démarré par `initVariant()`, le crochet faible du framework Arduino 2.0.17 qu'`initArduino()` appelle avant `setup()`
// (après `nvs_flash_init`), que ni le cœur ni la variante `esp32s3` ne définissent : `src/main.cpp` n'en sait rien.
// Contrat d'essai provisoire (choisi pour le contrôle à la main avec Chrome) : lignes `NIMBLE-TRIAL ...` sur le port série, annonce
// du service, écriture longue sur `configuration`, `{"received":N}` notifié sur `result`. Code jetable : la tranche 5 le remplace.
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <esp_system.h>
#include <cstdio>

namespace
{
    constexpr const char *ServiceUuid = "17ace2bd-4c65-40e8-a56d-1dd6de2d238e";
    constexpr const char *ConfigurationUuid = "7417d50b-571b-4fe2-bf14-79ebb731c87c";
    constexpr const char *ResultUuid = "197ff8e6-fb4e-408b-b87c-1b15e1fa4266";
    // Taille maximale d'un attribut : au-delà d'un paquet, Chrome passe par l'écriture longue (Prepare/Execute Write).
    constexpr uint16_t ConfigurationMaxBytes = 512;
    constexpr uint32_t PrintTaskStackBytes = 4096;

    char btMacText[sizeof "AA:BB:CC:DD:EE:FF"] = "";
    char advertisedName[sizeof "BuzzOLive-XXXX"] = "";
    bool advertising = false;
    NimBLECharacteristic *resultCharacteristic = nullptr;

    // Après chaque écriture acceptée sur `configuration` : `result` vaut `{"received":N}` (N octets de cette écriture), notifié, et une ligne série.
    class ConfigurationWrites : public NimBLECharacteristicCallbacks
    {
    public:
        void onWrite(NimBLECharacteristic *configuration) override
        {
            const auto received = static_cast<unsigned>(configuration->getDataLength());
            char json[sizeof "{\"received\":65535}"];
            const int length = snprintf(json, sizeof json, "{\"received\":%u}", received);
            resultCharacteristic->setValue(reinterpret_cast<const uint8_t *>(json), static_cast<size_t>(length));
            resultCharacteristic->notify();
            Serial.printf("NIMBLE-TRIAL RECEIVED %u\n", received);
        }
    };

    ConfigurationWrites configurationWrites;

    // `Serial.begin` n'est appelé que par `setup()`, après ce crochet : la tâche attend que l'UART existe
    // (`availableForWrite()` rend 0 tant que `begin` n'a pas tourné), écrit les deux lignes de démarrage, puis s'arrête.
    void PrintStartupLines(void *)
    {
        while (Serial.availableForWrite() == 0)
            vTaskDelay(pdMS_TO_TICKS(10));
        Serial.printf("NIMBLE-TRIAL BT-MAC %s\n", btMacText);
        if (advertising)
            Serial.printf("NIMBLE-TRIAL ADVERTISING %s\n", advertisedName);
        else
            Serial.println("NIMBLE-TRIAL ADVERTISING FAILED");
        vTaskDelete(nullptr);
    }

    void StartAdvertising()
    {
        // MAC Bluetooth (base + 1 sur ce buzzer : framework à deux adresses universelles, constaté le 2026-12-20), lue avant la pile : c'est l'adresse publique qu'elle annonce.
        uint8_t mac[6] = {};
        esp_read_mac(mac, ESP_MAC_BT);
        snprintf(btMacText, sizeof btMacText, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        snprintf(advertisedName, sizeof advertisedName, "BuzzOLive-%02X%02X", mac[4], mac[5]);

        NimBLEDevice::init(advertisedName);
        NimBLEServer *server = NimBLEDevice::createServer();
        NimBLEService *service = server->createService(ServiceUuid);
        NimBLECharacteristic *configuration = service->createCharacteristic(ConfigurationUuid, NIMBLE_PROPERTY::WRITE, ConfigurationMaxBytes);
        configuration->setCallbacks(&configurationWrites);
        resultCharacteristic = service->createCharacteristic(ResultUuid, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
        service->start();

        // Annonce : drapeaux (3 octets) et UUID 128 bits du service (18 octets), 21 sur 31. Réponse au scan : le nom (16 octets sur 31).
        NimBLEAdvertisementData advertisement;
        advertisement.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
        advertisement.setCompleteServices(NimBLEUUID(ServiceUuid));
        NimBLEAdvertisementData scanResponse;
        scanResponse.setName(advertisedName);
        NimBLEAdvertising *advertiser = NimBLEDevice::getAdvertising();
        advertiser->setAdvertisementData(advertisement);
        advertiser->setScanResponseData(scanResponse);
        // Sans fin (durée 0) ; NimBLE relance l'annonce à chaque déconnexion (`advertiseOnDisconnect`, vrai par défaut).
        advertising = advertiser->start();
    }
}

// Liaison C : le cœur (`esp32-hal-misc.c`) déclare et appelle ce crochet en C (`Arduino.h`, bloc `extern "C"`).
extern "C" void initVariant()
{
    StartAdvertising();
    xTaskCreate(PrintStartupLines, "nimbleTrialPrint", PrintTaskStackBytes, nullptr, 1, nullptr);
}
