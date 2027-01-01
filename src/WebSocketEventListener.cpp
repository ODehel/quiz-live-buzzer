#include "WebSocketEventListener.h"
#include "WebSocketsClient.h"

void WebSocketEventListener::Begin()
{
    client.onEvent([this](WStype_t type, uint8_t *payload, size_t length)
                   {
        switch (type)
        {
        case WStype_CONNECTED:
            buzzerEventTranslator.TranslateBuzzerEvent({BuzzerEventType::Connected, ""});
            break;
        case WStype_TEXT:
            buzzerEventTranslator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, std::string(reinterpret_cast<char *>(payload), length)});
            break;
        case WStype_DISCONNECTED:
            // La bibliothèque l'émet aussi, au tour suivant, pour un essai de connexion raté : `HubRelocation` cherche alors le hub, `ConnectionEventHandler` n'en fait rien.
            buzzerEventTranslator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, ""});
            break;
        default:
            break;
        } });
}

void WebSocketEventListener::Loop()
{
    client.loop();
}