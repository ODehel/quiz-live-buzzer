#ifndef WIFI_HTTP_STREAM_H
#define WIFI_HTTP_STREAM_H

#include <atomic>
#include <memory>
#include <string>
#include "HttpGetRequest.h"
#include "HttpResponseReader.h"
#include "HttpStream.h"
#include "PinnedTlsClient.h"

// Le client HTTPS en flux de l'ESP32 (US-FW-021 CA-12, US-FW-025 CA-3), sur `PinnedTlsClient`, sans rien qui bloque `loop()` (CA-10). La connexion TCP,
// la poignée de main TLS, la vérification du certificat du hub et l'envoi de la requête (`connect` et `write`, bloquants) partent dans une tâche FreeRTOS, sur le modèle de
// `TaskAsyncLogin` ; une fois la tâche finie, la réponse est lue par `available()`/`read()`, sans attente, et passée à
// `HttpResponseReader`.
// Statut négatif (`HttpResponseReader::failedStatus`) : `url` autre que `https://`, serveur injoignable ou certificat refusé, connexion fermée avant
// la fin de l'en-tête, en-tête illisible ou corps en `Transfer-Encoding`.
class WiFiHttpStream : public HttpStream
{
public:
    // L'état partagé avec la tâche de connexion : la tâche le lâche en finissant ; le dernier propriétaire détruit le client,
    // ce qui ferme sa connexion (`Close` pendant la connexion).
    struct Connection
    {
        std::atomic<bool> finished{false};
        bool connected = false;
        HttpGetRequest::Request request;
        PinnedTlsClient client; // avec sa copie de l'empreinte

        explicit Connection(const std::string &hubFingerprint) : client(hubFingerprint)
        {
        }
    };

private:
    const std::string &hubFingerprint; // lue à chaque `Get` : `setup()` la remplit après la construction des objets globaux
    std::shared_ptr<Connection> connection;
    HttpResponseReader reader;

    void Advance();

public:
    explicit WiFiHttpStream(const std::string &hubFingerprint) : hubFingerprint(hubFingerprint)
    {
    }

    void Get(const std::string &url, const std::string &authorization) override;
    std::optional<int> Status() override;
    size_t Read(uint8_t *bytes, size_t capacity) override;
    bool IsEnded() override;
    bool IsComplete() override;
    void Close() override;
};

#endif
