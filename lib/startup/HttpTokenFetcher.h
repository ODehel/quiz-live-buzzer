#ifndef HTTP_TOKEN_FETCHER_H
#define HTTP_TOKEN_FETCHER_H

#include <string>
#include "BuzzerConfiguration.h"
#include "TokenFetcher.h"
#include "HttpPoster.h"
#include "HubAddress.h"
#include "HubLocation.h"
#include "ServerCredentials.h"
#include "LoginRequestSerializer.h"
#include "LoginResponseDeserializer.h"

// Le login du buzzer (US-FW-005 CA-3, US-FW-025 CA-1) : `POST https://<hôte>:<port>/api/v1/token` vers le hub trouvé sur le réseau (US-FW-023 CA-6), avec le compte enregistré (US-FW-022 CA-8).
// Les deux sont lus à chaque login : `setup()` les remplit après la construction des objets globaux, et le hub peut changer d'adresse après une coupure (US-FW-023 CA-8).
class HttpTokenFetcher : public TokenFetcher
{
private:
    HttpPoster &httpPoster;
    const BuzzerConfiguration &configuration;
    const HubLocation &hubLocation;

public:
    HttpTokenFetcher(HttpPoster &httpPoster, const BuzzerConfiguration &configuration, const HubLocation &hubLocation) : httpPoster(httpPoster), configuration(configuration), hubLocation(hubLocation)
    {
    }

    LoginResult Fetch() override
    {
        LoginRequestSerializer loginRequestSerializer;
        const HubAddress hub = hubLocation.Get();
        const std::string url = "https://" + hub.host + ":" + std::to_string(hub.port) + "/api/v1/token";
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
