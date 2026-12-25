#ifndef HTTP_TOKEN_FETCHER_H
#define HTTP_TOKEN_FETCHER_H

#include <string>
#include "BuzzerConfiguration.h"
#include "TokenFetcher.h"
#include "HttpPoster.h"
#include "ServerCredentials.h"
#include "LoginRequestSerializer.h"
#include "LoginResponseDeserializer.h"

// Le login du buzzer (US-FW-005 CA-3) : `POST http://<hôte>:<port>/api/v1/token` avec le compte, tous lus dans la configuration enregistrée (US-FW-022 CA-8).
// La configuration est lue à chaque login : `setup()` la remplit après la construction des objets globaux, et elle ne change plus ensuite.
class HttpTokenFetcher : public TokenFetcher
{
private:
    HttpPoster &httpPoster;
    const BuzzerConfiguration &configuration;

public:
    HttpTokenFetcher(HttpPoster &httpPoster, const BuzzerConfiguration &configuration) : httpPoster(httpPoster), configuration(configuration)
    {
    }

    LoginResult Fetch() override
    {
        LoginRequestSerializer loginRequestSerializer;
        // Le hub ne parle pas TLS sur le réseau domestique : HTTP clair accepté, voir la dette « Login et page de configuration en HTTP clair » (DEBTS.md).
        const std::string url = "http://" + configuration.hubHost + ":" + std::to_string(configuration.hubPort) + "/api/v1/token"; // NOSONAR cpp:S5332 : dette acceptée, voir ci-dessus
        HttpResponse response = httpPoster.PostJson(url, loginRequestSerializer.SerializeLogin(ServerCredentials{configuration.accountName, configuration.accountPassword}));

        if (response.status == 200)
        {
            LoginResponseDeserializer loginResponseDeserializer;
            return LoginResult{LoginStatus::Success, loginResponseDeserializer.DeserializeToken(response.body)};
        }
        if (response.status == 401)
            return LoginResult{LoginStatus::InvalidCredentials, ""};
        if (response.status == 400)
            return LoginResult{LoginStatus::Rejected, ""};
        return LoginResult{LoginStatus::Failed, ""};
    }
};

#endif
