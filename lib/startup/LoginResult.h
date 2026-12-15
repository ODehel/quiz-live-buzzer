#ifndef LOGIN_RESULT_H
#define LOGIN_RESULT_H

#include <string>

enum class LoginStatus
{
    Success,
    InvalidCredentials,
    Rejected,
    Failed
};

struct LoginResult
{
    LoginStatus status;
    std::string token;
};

// Un login que réessayer ne corrigera pas : le démarrage ou la reconnexion s'arrête sur l'écran de refus (`401`, identifiants refusés ; `400`, corps mal formé).
inline bool StopsTheStartup(const LoginResult &login)
{
    return login.status == LoginStatus::InvalidCredentials || login.status == LoginStatus::Rejected;
}

#endif
