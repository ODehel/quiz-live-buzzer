#ifndef TOKEN_ACQUISITION_H
#define TOKEN_ACQUISITION_H

#include "LoginResult.h"
#include "TokenFetcher.h"
#include "Sleeper.h"
#include "WifiWaiter.h"

// Le login du démarrage, réessayé sans fin ; le Wi-Fi est attendu avant chaque essai, pour qu'une coupure de la box pendant les réessais ne laisse pas le buzzer sur « Connexion… ».
class TokenAcquisition
{
private:
    TokenFetcher &tokenFetcher;
    WifiWaiter &wifiWaiter;
    Sleeper &sleeper;
    const unsigned long retryDelayMilliseconds;

public:
    TokenAcquisition(TokenFetcher &tokenFetcher, WifiWaiter &wifiWaiter, Sleeper &sleeper, unsigned long retryDelayMilliseconds)
        : tokenFetcher(tokenFetcher), wifiWaiter(wifiWaiter), sleeper(sleeper), retryDelayMilliseconds(retryDelayMilliseconds)
    {
    }

    LoginResult Acquire()
    {
        while (true)
        {
            wifiWaiter.WaitUntilConnected();
            LoginResult result = tokenFetcher.Fetch();
            if (StopsTheLogin(result))
                return result;
            if (result.status == LoginStatus::Success && !result.token.empty())
                return result;
            sleeper.Sleep(retryDelayMilliseconds);
        }
    }
};

#endif
