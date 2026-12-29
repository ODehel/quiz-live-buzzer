#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <algorithm>
#include "WiFiHttpStream.h"
#include "HeapProbe.h"

namespace
{
    // Pile de la tâche : la poignée de main TLS (RSA), `write`, et le journal d'erreur d'Arduino sur un hub injoignable ; non mesurée, relevée au smoke test (`Stack left` de la ligne `TLS: connected`).
    constexpr uint32_t ConnectTaskStackBytes = 12288;
    constexpr UBaseType_t ConnectTaskPriority = 1;

    using SharedConnection = std::shared_ptr<WiFiHttpStream::Connection>;

    void RunConnect(void *parameter)
    {
        {
            std::unique_ptr<SharedConnection> argument{static_cast<SharedConnection *>(parameter)};
            WiFiHttpStream::Connection &connection = **argument;
            const std::string &text = connection.request.text;
            connection.connected = connection.client.connect(connection.request.host.c_str(), connection.request.port) == 1 &&
                                   connection.client.write(reinterpret_cast<const uint8_t *>(text.data()), text.size()) == text.size();
            connection.finished.store(true);
        }
        vTaskDelete(nullptr);
    }
}

void WiFiHttpStream::Get(const std::string &url, const std::string &authorization)
{
    Close();
    LogHeap("http-get");
    reader = HttpResponseReader{};
    const std::optional<HttpGetRequest::Request> request = HttpGetRequest::For(url, authorization);
    if (!request)
    {
        // `url` autre que `https://` : aucune connexion, la réponse est illisible.
        reader.OnConnectionClosed();
        return;
    }
    connection = std::make_shared<Connection>(hubFingerprint);
    connection->request = *request;
    auto *argument = new SharedConnection(connection);
    if (xTaskCreate(RunConnect, "http", ConnectTaskStackBytes, argument, ConnectTaskPriority, nullptr) != pdPASS)
    {
        // Pas de tâche : la connexion a échoué (`connected` reste faux).
        delete argument;
        connection->finished.store(true);
    }
}

// Lit l'en-tête octet par octet, sans attente (le corps reste sur la connexion pour `Read`) ; dit au lecteur la fermeture de la
// connexion une fois tous ses octets lus, ou l'échec de la connexion.
void WiFiHttpStream::Advance()
{
    if (!connection || !connection->finished.load())
        return;
    PinnedTlsClient &client = connection->client;
    while (!reader.Status() && client.available() > 0)
    {
        auto byte = static_cast<uint8_t>(client.read());
        reader.Receive(&byte, 1);
    }
    // En TLS, la fermeture n'est vue qu'une fois lus tous les octets reçus avant elle : `available()` et `connected()` rendent le reste d'un enregistrement avant de lire le suivant.
    if (!connection->connected || (!client.connected() && client.available() <= 0))
        reader.OnConnectionClosed();
}

std::optional<int> WiFiHttpStream::Status()
{
    Advance();
    return reader.Status();
}

size_t WiFiHttpStream::Read(uint8_t *bytes, size_t capacity)
{
    Advance();
    if (!connection || !connection->finished.load() || capacity == 0)
        return 0;
    const int available = connection->client.available();
    if (available <= 0)
        return 0;
    const int received = connection->client.read(bytes, std::min(capacity, static_cast<size_t>(available)));
    if (received <= 0)
        return 0;
    return reader.Receive(bytes, static_cast<size_t>(received));
}

bool WiFiHttpStream::IsEnded()
{
    Advance();
    return reader.IsEnded();
}

bool WiFiHttpStream::IsComplete()
{
    Advance();
    return reader.IsComplete();
}

void WiFiHttpStream::Close()
{
    // Pendant la connexion, la tâche garde le client et le détruit en finissant (son destructeur le ferme) ; après, il est fermé ici.
    if (connection && connection->finished.load())
        connection->client.stop();
    if (connection)
        LogHeap("http-closed");
    connection.reset();
}
