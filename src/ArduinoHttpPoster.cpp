#include <Arduino.h>
#include "ArduinoHttpPoster.h"
#include "BoundedHttpPost.h"
#include "HttpConnection.h"
#include "PinnedTlsClient.h"

namespace
{
    class TlsHttpConnection : public HttpConnection
    {
    private:
        PinnedTlsClient client; // son destructeur ferme la connexion

    public:
        explicit TlsHttpConnection(const std::string &hubFingerprint) : client(hubFingerprint)
        {
        }

        bool Open(const std::string &host, uint16_t port, unsigned long timeoutMilliseconds) override
        {
            return client.connect(host.c_str(), port, static_cast<int32_t>(timeoutMilliseconds)) == 1;
        }

        bool Write(const std::string &text) override
        {
            return client.write(reinterpret_cast<const uint8_t *>(text.data()), text.size()) == text.size();
        }

        size_t Read(uint8_t *bytes, size_t capacity) override
        {
            if (client.available() <= 0)
                return 0;
            const int received = client.read(bytes, capacity);
            return received > 0 ? static_cast<size_t>(received) : 0;
        }

        bool IsOpen() override
        {
            return client.connected() != 0;
        }
    };
}

HttpResponse ArduinoHttpPoster::PostJson(const std::string &url, const std::string &body)
{
    TlsHttpConnection connection{hubFingerprint};
    const HttpResponse response = BoundedHttpPost::Send(connection, url, body, clock, sleeper, timeoutMilliseconds);

    Serial.print("Login HTTP status: ");
    Serial.print(response.status);
    Serial.print(", body size: ");
    Serial.println(response.body.size());

    return response;
}
