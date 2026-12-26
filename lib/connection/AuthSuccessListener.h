#ifndef AUTH_SUCCESS_LISTENER_H
#define AUTH_SUCCESS_LISTENER_H

// Averti de l'`auth_success` d'une ouverture du WebSocket, une fois son écran dessiné (l'appairage Bluetooth s'arrête alors, US-FW-024 CA-2).
class AuthSuccessListener
{
public:
    virtual ~AuthSuccessListener() = default;
    virtual void OnAuthSuccess() = 0;
};

#endif
