#include <Arduino.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "PinnedTlsClient.h"

namespace
{
    // La connexion TCP d'un appelant sans délai (le son et la photo) : celui de `HTTPClient` et de la bibliothèque WebSockets, au lieu des 30 s de `WiFiClientSecure`.
    constexpr int32_t DefaultTimeoutMilliseconds = 5000;
    // La poignée de main s'ajoute à la connexion TCP ; 120 s par défaut dans le framework, pendant lesquelles `loop()` attendrait un hub muet.
    constexpr unsigned long HandshakeTimeoutSeconds = 5;
    constexpr uint32_t InternalHeap = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
}

PinnedTlsClient::PinnedTlsClient(const std::string &hubFingerprint) : hubFingerprint(hubFingerprint)
{
    setInsecure();
    setHandshakeTimeout(HandshakeTimeoutSeconds);
}

int PinnedTlsClient::ConnectPinned(const char *host, uint16_t port, int32_t timeoutMilliseconds)
{
    const unsigned long startedAt = millis();
    _timeout = timeoutMilliseconds;
    // Pas `connect(host, port)` ni sa variante à délai : elles rappellent les `connect` virtuels, donc cette fonction. Aucune autorité, aucun certificat client.
    if (WiFiClientSecure::connect(host, port, nullptr, nullptr, nullptr) != 1)
    {
        Serial.printf("TLS: could not connect to %s:%u.\n", host, static_cast<unsigned>(port));
        return 0;
    }
    // Sans nom d'hôte : `verify` le chercherait dans le certificat, qui n'est lié à aucune adresse (constat 4).
    if (!verify(hubFingerprint.c_str(), nullptr))
    {
        stop();
        Serial.printf("TLS: certificate refused from %s:%u, nothing sent.\n", host, static_cast<unsigned>(port));
        return 0;
    }
    // Jamais `heap_caps_get_largest_free_block` : il parcourt le tas interruptions coupées et a déclenché le chien de garde.
    Serial.printf("TLS: connected to %s:%u in %lu ms, certificate accepted. Free internal heap: %u, lowest %u. Stack left: %u.\n", host, static_cast<unsigned>(port),
                  millis() - startedAt, static_cast<unsigned>(heap_caps_get_free_size(InternalHeap)), static_cast<unsigned>(heap_caps_get_minimum_free_size(InternalHeap)),
                  static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
    return 1;
}

int PinnedTlsClient::connect(IPAddress ip, uint16_t port)
{
    return ConnectPinned(ip.toString().c_str(), port, DefaultTimeoutMilliseconds);
}

int PinnedTlsClient::connect(IPAddress ip, uint16_t port, int32_t timeoutMilliseconds)
{
    return ConnectPinned(ip.toString().c_str(), port, timeoutMilliseconds);
}

int PinnedTlsClient::connect(const char *host, uint16_t port)
{
    return ConnectPinned(host, port, DefaultTimeoutMilliseconds);
}

int PinnedTlsClient::connect(const char *host, uint16_t port, int32_t timeoutMilliseconds)
{
    return ConnectPinned(host, port, timeoutMilliseconds);
}
