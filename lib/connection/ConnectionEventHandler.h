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
#include "OutOfGameDisplay.h"
#include "LinkStateDisplay.h"
#include "AcceptedTokenListener.h"

class ConnectionEventHandler : public ConnectionEventListener, public SessionPoller
{
private:
    ReconnectionPolicy &reconnectionPolicy;
    HubMessageDispatcher &hubMessageDispatcher;
    SessionMessageSender &sessionMessageSender;
    MessageDeserializer messageDeserializer;
    MessageRenderer &messageRenderer;
    OutOfGameDisplay &outOfGameDisplay;
    LinkStateDisplay &linkStateDisplay;
    NetworkHalt &networkHalt;
    AcceptedTokenListener &acceptedTokenListener;
    // Les `auth_refresh` envoyés sur la connexion en cours dont l'`auth_success` n'est pas encore revenu (US-FW-007 CA-6). Un compteur et non
    // un drapeau : un login de renouvellement se termine et envoie `auth_refresh`, puis un nouveau `token_expiring_soon` arrive avant l'`auth_success`
    // (CA-5, CA-8 : un seul login à la fois, mais pas un seul `auth_refresh` sans réponse). Il compte à l'envoi, pas à la demande : un login échoué,
    // refusé ou dépassé n'envoie rien et n'attend aucune réponse.
    // Remis à 0 à l'ouverture d'une connexion : la réponse d'une connexion fermée ne viendra jamais, et l'`auth_success` suivant une ouverture s'affiche.
    int pendingAuthRefreshReplies = 0;

    void PropagateEliminationIfAny()
    {
        if (!reconnectionPolicy.IsEliminated())
            return;
        // Le login en vol est abandonné, son résultat jeté : rien n'est lu ni envoyé après l'élimination (US-FW-005 CA-12, US-FW-007 CA-9).
        sessionMessageSender.Abandon();
        // Un réseau déjà arrêté (refus du login, US-FW-006 CA-10) garde son écran : « Hors jeu » ne le remplace pas, et ne s'affiche qu'une fois.
        if (!networkHalt.IsHalted())
            outOfGameDisplay.ShowOutOfGame();
        hubMessageDispatcher.OnEliminated();
        networkHalt.Halt();
    }

    // La liaison est coupée dès la perte de la connexion établie et le reste jusqu'à l'`auth_success` suivant (US-FW-015 CA-1, CA-4) :
    // les appuis sont ignorés et l'écran de coupure affiche la tentative en cours. Rien avant le premier `auth_success` (CA-6), ni une fois
    // le réseau arrêté : l'élimination arrête le réseau (« Hors jeu » est terminal, jamais « 4/3 »), tout comme le refus du login.
    void ShowLinkLostIfAny()
    {
        if (!reconnectionPolicy.IsArmed() || networkHalt.IsHalted())
            return;
        hubMessageDispatcher.OnLinkLost();
        linkStateDisplay.ShowLinkLost(reconnectionPolicy.CurrentAttempt());
    }

public:
    ConnectionEventHandler(ReconnectionPolicy &reconnectionPolicy, HubMessageDispatcher &hubMessageDispatcher, SessionMessageSender &sessionMessageSender, MessageRenderer &messageRenderer, OutOfGameDisplay &outOfGameDisplay, LinkStateDisplay &linkStateDisplay, NetworkHalt &networkHalt, AcceptedTokenListener &acceptedTokenListener)
        : reconnectionPolicy(reconnectionPolicy), hubMessageDispatcher(hubMessageDispatcher), sessionMessageSender(sessionMessageSender), messageRenderer(messageRenderer), outOfGameDisplay(outOfGameDisplay), linkStateDisplay(linkStateDisplay), networkHalt(networkHalt), acceptedTokenListener(acceptedTokenListener)
    {
    }

    void OnConnectionEstablished() override
    {
        pendingAuthRefreshReplies = 0;
        // Avant `SendAuth` : l'`auth` part plus tard (`PollLogin`), après que le suivi a vidé ses attentes.
        acceptedTokenListener.OnConnectionEstablished();
        sessionMessageSender.SendAuth();
    }

    void OnConnectionLost() override
    {
        // Fermer le client émet une déconnexion : une fermeture voulue n'est ni un échec ni une élimination (CA-11).
        if (networkHalt.IsHalted())
            return;
        sessionMessageSender.OnConnectionClosed();
        reconnectionPolicy.OnConnectionLost();
        PropagateEliminationIfAny();
        ShowLinkLostIfAny();
    }

    void OnConnectionAttemptFailed() override
    {
        reconnectionPolicy.OnReconnectFailed();
        PropagateEliminationIfAny();
        ShowLinkLostIfAny();
    }

    // Un tour de `loop()` : recueille le login terminé ou dépassé (US-FW-005 CA-9, US-FW-007 CA-2). Un `auth_refresh` envoyé attend son `auth_success` (CA-6).
    void PollSession() override
    {
        if (sessionMessageSender.PollLogin())
            pendingAuthRefreshReplies++;
    }

    void OnMessageReceived(const std::string &message) override
    {
        if (reconnectionPolicy.IsEliminated())
            return;

        std::optional<HubMessage> parsed = messageDeserializer.Parse(message);
        if (!parsed)
            return;

        HubMessage hubMessage = *parsed;
        const std::string &type = hubMessage.Type();
        const bool isAuthSuccess = type == "auth_success";
        // Les deux chemins : la réponse à un `auth_refresh` comme l'`auth_success` d'une ouverture.
        if (isAuthSuccess)
            acceptedTokenListener.OnAuthSuccess();
        // La réponse à un `auth_refresh` ne change ni l'écran, ni le bandeau, ni le mode : seul le compteur d'élimination repart à 0 (CA-6).
        if (isAuthSuccess && pendingAuthRefreshReplies > 0)
        {
            pendingAuthRefreshReplies--;
            reconnectionPolicy.OnAuthSuccess();
            return;
        }
        messageRenderer.Apply(hubMessage);
        if (isAuthSuccess)
        {
            reconnectionPolicy.OnAuthSuccess();
            hubMessageDispatcher.OnLinkEstablished();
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