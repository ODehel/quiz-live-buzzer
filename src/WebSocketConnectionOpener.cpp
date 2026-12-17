#include "WebSocketConnectionOpener.h"
#include "WebSocketsClient.h"

void WebSocketConnectionOpener::SetReconnectInterval(unsigned long milliseconds)
{
    client.setReconnectInterval(milliseconds);
}

void WebSocketConnectionOpener::Open()
{
    client.begin(configuration.hubHost.c_str(), static_cast<uint16_t>(configuration.hubPort), path);
}
