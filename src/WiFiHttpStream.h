#ifndef WIFI_HTTP_STREAM_H
#define WIFI_HTTP_STREAM_H

#include <WiFi.h>
#include <atomic>
#include <memory>
#include <string>
#include "HttpGetRequest.h"
#include "HttpResponseReader.h"
#include "HttpStream.h"

// Le client HTTP en flux de l'ESP32 (US-FW-021 CA-12), sur `WiFiClient`, sans rien qui bloque `loop()` (CA-10). La connexion TCP
// et l'envoi de la requête (résolution du nom, `connect` et `write`, bloquants) partent dans une tâche FreeRTOS, sur le modèle de
// `TaskAsyncLogin` ; une fois la tâche finie, la réponse est lue par `available()`/`read()`, sans attente, et passée à
// `HttpResponseReader`.
// Statut négatif (`HttpResponseReader::failedStatus`) : `url` autre que `http://`, serveur injoignable, connexion fermée avant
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
        WiFiClient client;
    };

private:
    std::shared_ptr<Connection> connection;
    HttpResponseReader reader;

    void Advance();

public:
    void Get(const std::string &url, const std::string &authorization) override;
    std::optional<int> Status() override;
    size_t Read(uint8_t *bytes, size_t capacity) override;
    bool IsEnded() override;
    bool IsComplete() override;
    void Close() override;
};

#endif
