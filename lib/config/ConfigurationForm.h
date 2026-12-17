#ifndef CONFIGURATION_FORM_H
#define CONFIGURATION_FORM_H

#include <algorithm>
#include <cstddef>
#include <string>
#include "ConfigurationValidation.h"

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

// Un champ du formulaire : son nom dans le corps envoyé, son libellé, son type et sa valeur saisie.
struct FormField
{
    ConfigurationField field;
    const char *name;
    const char *label;
    bool isPassword;
    std::string ConfigurationForm::*value;
};

// Les six champs, dans l'ordre de la page (CA-7) : un seul endroit pour la page et pour la lecture du corps.
inline const FormField FormFields[] = {
    {ConfigurationField::WifiSsid, "wifiSsid", "Nom du Wi-Fi", false, &ConfigurationForm::wifiSsid},
    {ConfigurationField::WifiPassword, "wifiPassword", "Mot de passe du Wi-Fi", true, &ConfigurationForm::wifiPassword},
    {ConfigurationField::HubHost, "hubHost", "Adresse du hub", false, &ConfigurationForm::hubHost},
    {ConfigurationField::HubPort, "hubPort", "Port du hub", false, &ConfigurationForm::hubPort},
    {ConfigurationField::AccountName, "accountName", "Nom du compte", false, &ConfigurationForm::accountName},
    {ConfigurationField::AccountPassword, "accountPassword", "Mot de passe du compte", true, &ConfigurationForm::accountPassword},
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
        for (const FormField &formField : FormFields)
            if (name == formField.name)
                form.*formField.value = value;
        start = end + 1;
    }
    return form;
}

#endif
