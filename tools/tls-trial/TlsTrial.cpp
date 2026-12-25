// Essai de flash, de tas et de comportement d'un client TLS à empreinte épinglée sur le Basic (Arduino 2.0.17) et sur l'Advance (Arduino 3.3.9) (US-FW-025 tranche 1, constats 1 et 3).
// Compilé par l'env `esp32-tls-trial` seulement, avec tout `src/` : le firmware joué tourne tel quel (il se connecte au Wi-Fi avec la configuration enregistrée),
// sans une ligne changée. Démarré par `initVariant()`, le crochet faible du framework Arduino 2.0.17 appelé avant `setup()` (même mécanisme que `tools/nimble-trial`).
// Contrat d'essai provisoire (lu par le script de smoke) : lignes `TLS-TRIAL ...` sur le port série, 115 200 bauds. Code jetable : la tranche 4 le remplace.
//
// Une fois le Wi-Fi connecté, la tâche lit dans la configuration enregistrée (`nvs`, espace `buzzer`, clé `configuration`) `hubHost`, `hubPort` et `hubFingerprint`
// (64 chiffres hexadécimaux, le champ de US-FW-025 CA-4), puis joue trois cas contre un serveur TLS écoutant à cette adresse :
//   1. `pinned`       : l'empreinte enregistrée ; la poignée de main aboutit, l'empreinte est acceptée, une requête `GET /tls-trial-pinned` part ;
//   2. `wrong`        : la même empreinte dont le premier chiffre est changé ; elle doit être refusée, et rien ne part (aucun `GET /tls-trial-wrong`) ;
//   3. `pinned-again` : comme le cas 1, pour voir si le tas revient au même niveau (fuite).
// Le cas 1 prouve aussi que les dates du certificat sont ignorées : le buzzer n'a pas d'horloge (1970), un certificat valide aujourd'hui est « pas encore valable » pour lui.
// C'est l'appelant qui décide d'envoyer la requête (jamais le client TLS) : l'empreinte est vérifiée avant le premier octet applicatif.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include <ctime>
#include <string>

namespace
{
    constexpr uint32_t TaskStackBytes = 16384;
    constexpr uint32_t WifiWaitMilliseconds = 90000;
    constexpr int32_t ConnectTimeoutMilliseconds = 10000;
    constexpr size_t FingerprintDigits = 64;

    struct Target
    {
        std::string host;
        uint16_t port = 0;
        std::string fingerprint;
    };

    // `Serial.begin` n'est appelé que par `setup()`, après ce crochet : la tâche attend que l'UART existe (`availableForWrite()` rend 0 tant que `begin` n'a pas tourné).
    void WaitForSerial()
    {
        while (Serial.availableForWrite() == 0)
            vTaskDelay(pdMS_TO_TICKS(10));
    }

    // Les trois champs, tels qu'enregistrés ; un champ absent reste vide (0 pour le port).
    Target ReadTarget()
    {
        Target target;
        Preferences preferences;
        if (!preferences.begin("buzzer", true))
            return target;
        const String block = preferences.isKey("configuration") ? preferences.getString("configuration") : String();
        preferences.end();
        JsonDocument document;
        if (deserializeJson(document, block.c_str()))
            return target;
        target.host = document["hubHost"] | "";
        // `tlsPort` (champ d'essai, absent du firmware normal) : le serveur TLS de l'essai écoute à part du port que le firmware joue pour son login HTTP,
        // pour que les deux ne se gênent pas ; sans lui, `hubPort`.
        const int tlsPort = document["tlsPort"] | 0;
        target.port = static_cast<uint16_t>(tlsPort != 0 ? tlsPort : (document["hubPort"] | 0));
        target.fingerprint = document["hubFingerprint"] | "";
        return target;
    }

    // Le compteur du tas, sans le parcourir : `heap_caps_get_largest_free_block` parcourt tout le tas interruptions coupées et a déclenché le chien de garde (essai du 2026-12-25).
    uint32_t FreeInternalHeap()
    {
        return static_cast<uint32_t>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    }

    // La PSRAM libre : sur l'Advance (ESP-IDF 5), mbedTLS peut y placer ses tampons, ce qui change ce que le tas interne montre.
    uint32_t FreePsram()
    {
        return static_cast<uint32_t>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    }

    // Une ligne de progression, vidée aussitôt : si la carte plante, la dernière ligne lue dit où.
    void Step(const char *name, const char *what)
    {
        Serial.printf("TLS-TRIAL STEP %s %s\n", name, what);
        Serial.flush();
    }

    // Un cas : connexion TLS sans vérification d'autorité (`setInsecure`, aucune autorité n'a signé ce certificat), puis l'empreinte comparée au SHA-256 du certificat présenté.
    // `verify` ne regarde ni les dates ni le nom ; l'empreinte est la seule autorité (constats 3 et 4).
    void RunCase(const char *name, const Target &target, const std::string &fingerprint)
    {
        const uint32_t heapBefore = FreeInternalHeap();
        const uint32_t psramBefore = FreePsram();
        Step(name, "begin");
        const uint32_t startedAt = millis();
        WiFiClientSecure client;
        client.setInsecure();
        Step(name, "connecting");
        const bool connected = client.connect(target.host.c_str(), target.port, ConnectTimeoutMilliseconds);
        const uint32_t handshakeMilliseconds = millis() - startedAt;
        const uint32_t heapDuring = FreeInternalHeap();
        const uint32_t psramDuring = FreePsram();
        Step(name, "verifying");
        const bool accepted = connected && client.verify(fingerprint.c_str(), nullptr);
        Serial.printf("TLS-TRIAL CASE %s CONNECTED %d VERIFIED %d HANDSHAKE_MS %u HEAP_BEFORE %u HEAP_DURING %u MIN_FREE_DURING %u PSRAM_BEFORE %u PSRAM_DURING %u\n", name,
                      connected ? 1 : 0, accepted ? 1 : 0, static_cast<unsigned>(handshakeMilliseconds), static_cast<unsigned>(heapBefore),
                      static_cast<unsigned>(heapDuring), static_cast<unsigned>(ESP.getMinFreeHeap()), static_cast<unsigned>(psramBefore),
                      static_cast<unsigned>(psramDuring));
        Serial.flush();
        // Les octets que le serveur renvoie après la requête : preuve, côté buzzer, qu'il l'a reçue (`openssl s_server -www` répond à toute requête lue).
        size_t responseBytes = 0;
        if (accepted)
        {
            // Le premier (et le seul) octet applicatif : après la vérification, jamais avant.
            client.printf("GET /tls-trial-%s HTTP/1.0\r\n\r\n", name);
            client.flush();
            const uint32_t waitUntil = millis() + 3000;
            while (client.connected() && millis() < waitUntil)
            {
                const int available = client.available();
                if (available > 0)
                {
                    uint8_t discard[256];
                    const int read = client.read(discard, sizeof discard);
                    if (read > 0)
                        responseBytes += static_cast<size_t>(read);
                }
                else
                    vTaskDelay(pdMS_TO_TICKS(20));
            }
        }
        Step(name, "closing");
        client.stop();
        // Le tas se rend à la fermeture de la connexion : on laisse la pile finir avant de mesurer.
        vTaskDelay(pdMS_TO_TICKS(500));
        Serial.printf("TLS-TRIAL CASE %s CLOSED HEAP_AFTER %u MIN_FREE_EVER %u RESPONSE_BYTES %u PSRAM_AFTER %u\n", name, static_cast<unsigned>(FreeInternalHeap()),
                      static_cast<unsigned>(ESP.getMinFreeHeap()), static_cast<unsigned>(responseBytes), static_cast<unsigned>(FreePsram()));
    }

    // Même empreinte, premier chiffre changé : forcément différente du SHA-256 du certificat.
    std::string WrongFingerprint(const std::string &fingerprint)
    {
        std::string wrong = fingerprint;
        wrong[0] = wrong[0] == '0' ? '1' : '0';
        return wrong;
    }

    void RunTrial(void *)
    {
        WaitForSerial();
        Serial.println("TLS-TRIAL START");
        const uint32_t waitUntil = millis() + WifiWaitMilliseconds;
        while (WiFi.status() != WL_CONNECTED && millis() < waitUntil)
            vTaskDelay(pdMS_TO_TICKS(250));
        if (WiFi.status() != WL_CONNECTED)
        {
            Serial.println("TLS-TRIAL FAILED NO-WIFI");
            vTaskDelete(nullptr);
        }
        const Target target = ReadTarget();
        if (target.host.empty() || target.port == 0 || target.fingerprint.size() != FingerprintDigits)
        {
            Serial.println("TLS-TRIAL FAILED NO-CONFIGURATION");
            vTaskDelete(nullptr);
        }
        const time_t now = time(nullptr);
        Serial.printf("TLS-TRIAL TARGET %s:%u CLOCK_YEAR %d\n", target.host.c_str(), static_cast<unsigned>(target.port), 1900 + localtime(&now)->tm_year);
        Serial.flush();
        Serial.printf("TLS-TRIAL HEAP_AT_START %u PSRAM_AT_START %u\n", static_cast<unsigned>(FreeInternalHeap()), static_cast<unsigned>(FreePsram()));
        Serial.flush();
        RunCase("pinned", target, target.fingerprint);
        RunCase("wrong", target, WrongFingerprint(target.fingerprint));
        RunCase("pinned-again", target, target.fingerprint);
        Serial.println("TLS-TRIAL DONE");
        vTaskDelete(nullptr);
    }
}

// Appelé par `initArduino()` avant `setup()` : `src/main.cpp` n'en sait rien.
extern "C" void initVariant()
{
    xTaskCreate(RunTrial, "tlsTrial", TaskStackBytes, nullptr, 1, nullptr);
}
