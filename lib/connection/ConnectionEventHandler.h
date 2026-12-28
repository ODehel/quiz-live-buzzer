#ifndef CONNECTION_EVENT_HANDLER_H
#define CONNECTION_EVENT_HANDLER_H

#include <optional>
#include <string>
#include "ReconnectionPolicy.h"
#include "HubMessageDispatcher.h"
#include "SessionMessageSender.h"
#include "SessionPoller.h"
#include "MessageDeserializer.h"
#include "ConnectionEventListener.h"
#include "MessageRenderer.h"
#include "NetworkHalt.h"
#include "LinkStateDisplay.h"
#include "AcceptedTokenListener.h"
#include "AuthSuccessListener.h"

class ConnectionEventHandler : public ConnectionEventListener, public SessionPoller
{
private:
    ReconnectionPolicy &reconnectionPolicy;
    HubMessageDispatcher &hubMessageDispatcher;
    SessionMessageSender &sessionMessageSender;
    MessageDeserializer messageDeserializer;
    MessageRenderer &messageRenderer;
    LinkStateDisplay &linkStateDisplay;
    NetworkHalt &networkHalt;
    AcceptedTokenListener &acceptedTokenListener;
    AuthSuccessListener &authSuccessListener;

    // La liaison est coupée dès la perte de la connexion établie et le reste jusqu'à l'`auth_success` suivant (US-FW-015 CA-1, CA-4) :
    // les appuis sont ignorés et l'écran de coupure s'affiche. Rien avant le premier `auth_success` (CA-6), ni une fois le réseau arrêté par le refus du login.
    void ShowLinkLostIfAny()
    {
        if (!reconnectionPolicy.IsArmed() || networkHalt.IsHalted())
            return;
        hubMessageDispatcher.OnLinkLost();
        linkStateDisplay.ShowLinkLost(reconnectionPolicy.CurrentAttempt());
    }

public:
    ConnectionEventHandler(ReconnectionPolicy &reconnectionPolicy, HubMessageDispatcher &hubMessageDispatcher, SessionMessageSender &sessionMessageSender, MessageRenderer &messageRenderer, LinkStateDisplay &linkStateDisplay, NetworkHalt &networkHalt, AcceptedTokenListener &acceptedTokenListener, AuthSuccessListener &authSuccessListener)
        : reconnectionPolicy(reconnectionPolicy), hubMessageDispatcher(hubMessageDispatcher), sessionMessageSender(sessionMessageSender), messageRenderer(messageRenderer), linkStateDisplay(linkStateDisplay), networkHalt(networkHalt), acceptedTokenListener(acceptedTokenListener), authSuccessListener(authSuccessListener)
    {
    }

    void OnConnectionEstablished() override
    {
        // Avant `SendAuth` : l'`auth` part plus tard (`PollLogin`), après que le suivi a vidé ses attentes.
        acceptedTokenListener.OnConnectionEstablished();
        sessionMessageSender.SendAuth();
    }

    void OnConnectionLost() override
    {
        // Fermer le client émet une déconnexion : une fermeture voulue n'est pas une coupure (US-FW-006 CA-11).
        if (networkHalt.IsHalted())
            return;
        sessionMessageSender.OnConnectionClosed();
        reconnectionPolicy.OnConnectionLost();
        ShowLinkLostIfAny();
    }

    void OnConnectionAttemptFailed() override
    {
        reconnectionPolicy.OnReconnectFailed();
        ShowLinkLostIfAny();
    }

    // Un tour de `loop()` : recueille le login terminé ou dépassé (US-FW-005 CA-9, US-FW-007 CA-2). Le jeton envoyé est connu du suivi par `TokenSentListener`.
    void PollSession() override
    {
        sessionMessageSender.PollLogin();
    }

    void OnMessageReceived(const std::string &message) override
    {
        std::optional<HubMessage> parsed = messageDeserializer.Parse(message);
        if (!parsed)
            return;

        HubMessage hubMessage = *parsed;
        const std::string &type = hubMessage.Type();
        const bool isAuthSuccess = type == "auth_success";
        // Les deux chemins : la réponse à un `auth_refresh` comme l'`auth_success` d'une ouverture.
        const bool answersAnAuthRefresh = isAuthSuccess && acceptedTokenListener.OnAuthSuccess();
        // La réponse à un `auth_refresh` ne change ni l'écran, ni le bandeau, ni le mode (US-FW-007 CA-6).
        if (answersAnAuthRefresh)
        {
            reconnectionPolicy.OnAuthSuccess();
            return;
        }
        messageRenderer.Apply(hubMessage);
        if (isAuthSuccess)
        {
            reconnectionPolicy.OnAuthSuccess();
            hubMessageDispatcher.OnLinkEstablished();
            authSuccessListener.OnAuthSuccess();
        }
        else if (type == "token_expiring_soon")
        {
            sessionMessageSender.SendAuthRefresh();
        }
        else
            hubMessageDispatcher.Dispatch(hubMessage);
    }
};

#endif