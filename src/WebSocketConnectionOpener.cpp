#include "WebSocketConnectionOpener.h"
#include "WebSocketsClient.h"

void WebSocketConnectionOpener::SetReconnectInterval(unsigned long milliseconds)
{
    client.setReconnectInterval(milliseconds);
}

void WebSocketConnectionOpener::Open()
{
    client.begin(hub.host.c_str(), hub.port, path);
}
