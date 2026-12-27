#include <Arduino.h>
#include <WebSocketsNetworkClientSecure.h>
#include <cstring>
#include "PinnedTlsClient.h"
#include "PinnedWebSocketsNetwork.h"

namespace
{
    // Vide tant que `UseHubFingerprint` n'a pas été appelé : aucun certificat n'est alors accepté.
    std::string hubFingerprint;
}

void PinnedWebSocketsNetwork::UseHubFingerprint(const std::string &fingerprint)
{
    hubFingerprint = fingerprint;
}

struct WebSocketsNetworkClient::Impl
{
    PinnedTlsClient client{hubFingerprint};
};

// Le client de `ws://` est lui aussi celui du TLS épinglé : la bibliothèque n'a aucun moyen d'ouvrir une connexion en clair (CA-8).
// Les constructeurs qui prennent un `WiFiClient` ouvert (côté serveur de la bibliothèque) ne sont pas définis : s'en servir ne se lie pas.
WebSocketsNetworkClient::WebSocketsNetworkClient() : _impl(new Impl())
{
}

WebSocketsNetworkClient::~WebSocketsNetworkClient() = default;

int WebSocketsNetworkClient::connect(IPAddress ip, uint16_t port)
{
    return _impl->client.connect(ip, port);
}

int WebSocketsNetworkClient::connect(const char *host, uint16_t port)
{
    return _impl->client.connect(host, port);
}

int WebSocketsNetworkClient::connect(const char *host, uint16_t port, int32_t timeout)
{
    return _impl->client.connect(host, port, timeout);
}

size_t WebSocketsNetworkClient::write(uint8_t byte)
{
    return _impl->client.write(byte);
}

size_t WebSocketsNetworkClient::write(const uint8_t *bytes, size_t size)
{
    return _impl->client.write(bytes, size);
}

size_t WebSocketsNetworkClient::write(const char *text)
{
    return _impl->client.write(reinterpret_cast<const uint8_t *>(text), std::strlen(text));
}

int WebSocketsNetworkClient::available()
{
    return _impl->client.available();
}

int WebSocketsNetworkClient::read()
{
    return _impl->client.read();
}

int WebSocketsNetworkClient::read(uint8_t *bytes, size_t size)
{
    return _impl->client.read(bytes, size);
}

int WebSocketsNetworkClient::peek()
{
    return _impl->client.peek();
}

void WebSocketsNetworkClient::flush()
{
    _impl->client.flush();
}

void WebSocketsNetworkClient::stop()
{
    _impl->client.stop();
}

uint8_t WebSocketsNetworkClient::connected()
{
    return _impl->client.connected();
}

WebSocketsNetworkClient::operator bool()
{
    return connected() != 0;
}

// Le client de `wss://` : le même. La bibliothèque redéclare chaque méthode, chacune passe à la classe de base.
WebSocketsNetworkClientSecure::WebSocketsNetworkClientSecure() = default;

WebSocketsNetworkClientSecure::~WebSocketsNetworkClientSecure() = default;

int WebSocketsNetworkClientSecure::connect(IPAddress ip, uint16_t port)
{
    return WebSocketsNetworkClient::connect(ip, port);
}

int WebSocketsNetworkClientSecure::connect(const char *host, uint16_t port)
{
    return WebSocketsNetworkClient::connect(host, port);
}

int WebSocketsNetworkClientSecure::connect(const char *host, uint16_t port, int32_t timeout)
{
    return WebSocketsNetworkClient::connect(host, port, timeout);
}

size_t WebSocketsNetworkClientSecure::write(uint8_t byte)
{
    return WebSocketsNetworkClient::write(byte);
}

size_t WebSocketsNetworkClientSecure::write(const uint8_t *bytes, size_t size)
{
    return WebSocketsNetworkClient::write(bytes, size);
}

size_t WebSocketsNetworkClientSecure::write(const char *text)
{
    return WebSocketsNetworkClient::write(text);
}

int WebSocketsNetworkClientSecure::available()
{
    return WebSocketsNetworkClient::available();
}

int WebSocketsNetworkClientSecure::read()
{
    return WebSocketsNetworkClient::read();
}

int WebSocketsNetworkClientSecure::read(uint8_t *bytes, size_t size)
{
    return WebSocketsNetworkClient::read(bytes, size);
}

int WebSocketsNetworkClientSecure::peek()
{
    return WebSocketsNetworkClient::peek();
}

void WebSocketsNetworkClientSecure::flush()
{
    WebSocketsNetworkClient::flush();
}

void WebSocketsNetworkClientSecure::stop()
{
    WebSocketsNetworkClient::stop();
}

uint8_t WebSocketsNetworkClientSecure::connected()
{
    return WebSocketsNetworkClient::connected();
}

WebSocketsNetworkClientSecure::operator bool()
{
    return connected() != 0;
}

// Les réglages de confiance de la bibliothèque sont sans effet : seule l'empreinte compte, posée par `UseHubFingerprint`. La bibliothèque appelle `setInsecure()` avant de se connecter.
void WebSocketsNetworkClientSecure::setInsecure()
{
    // Rien : `PinnedTlsClient` épingle déjà.
}

void WebSocketsNetworkClientSecure::setCACert(const char *)
{
    // Rien : aucune autorité.
}

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 4)
void WebSocketsNetworkClientSecure::setCACertBundle(const uint8_t *, size_t)
#else
void WebSocketsNetworkClientSecure::setCACertBundle(const uint8_t *)
#endif
{
    // Rien : aucune autorité.
}

void WebSocketsNetworkClientSecure::setCertificate(const char *)
{
    // Rien : le buzzer ne présente pas de certificat.
}

void WebSocketsNetworkClientSecure::setPrivateKey(const char *)
{
    // Rien : le buzzer ne présente pas de certificat.
}

bool WebSocketsNetworkClientSecure::verify(const char *fingerprint, const char *domainName)
{
    return _impl->client.verify(fingerprint, domainName);
}
