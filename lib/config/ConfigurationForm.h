#ifndef CONFIGURATION_FORM_H
#define CONFIGURATION_FORM_H

#include <algorithm>
#include <cstddef>
#include <string>

// Les six champs du formulaire de la page, tels que saisis (le port en texte) : rien n'est encore validé (US-FW-022 CA-15).
struct ConfigurationForm
{
    std::string wifiSsid;
    std::string wifiPassword;
    std::string hubHost;
    std::string hubPort;
    std::string accountName;
    std::string accountPassword;
};

// Les champs d'un corps `application/x-www-form-urlencoded`, par leur nom.
inline ConfigurationForm DecodedForm(const std::string &body)
{
    ConfigurationForm form;
    size_t start = 0;
    while (start <= body.size())
    {
        const size_t end = std::min(body.find('&', start), body.size());
        const std::string pair = body.substr(start, end - start);
        const size_t equals = pair.find('=');
        const std::string name = pair.substr(0, equals);
        const std::string value = equals == std::string::npos ? "" : pair.substr(equals + 1);
        if (name == "wifiSsid")
            form.wifiSsid = value;
        else if (name == "wifiPassword")
            form.wifiPassword = value;
        else if (name == "hubHost")
            form.hubHost = value;
        else if (name == "hubPort")
            form.hubPort = value;
        else if (name == "accountName")
            form.accountName = value;
        else if (name == "accountPassword")
            form.accountPassword = value;
        start = end + 1;
    }
    return form;
}

#endif
