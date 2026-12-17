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

// La valeur d'un chiffre hexadécimal, majuscule ou minuscule ; -1 pour tout autre caractère.
inline int HexadecimalDigit(char character)
{
    if (character >= '0' && character <= '9')
        return character - '0';
    if (character >= 'A' && character <= 'F')
        return character - 'A' + 10;
    if (character >= 'a' && character <= 'f')
        return character - 'a' + 10;
    return -1;
}

// Une valeur décodée : « + » devient une espace, « %XX » l'octet XX ; un « % » sans deux chiffres hexadécimaux reste tel quel. Les octets sont gardés tels quels, sans contrôle de l'UTF-8.
inline std::string DecodedValue(const std::string &encoded)
{
    std::string decoded;
    // Lire à `size()` rend l'octet nul (C++11), qui n'est pas un chiffre : l'évaluation du « % » s'arrête avant de dépasser la fin.
    for (size_t index = 0; index < encoded.size(); ++index)
    {
        if (encoded[index] == '+')
            decoded += ' ';
        else if (encoded[index] == '%' && HexadecimalDigit(encoded[index + 1]) >= 0 && HexadecimalDigit(encoded[index + 2]) >= 0)
        {
            decoded += static_cast<char>(HexadecimalDigit(encoded[index + 1]) * 16 + HexadecimalDigit(encoded[index + 2]));
            index += 2;
        }
        else
            decoded += encoded[index];
    }
    return decoded;
}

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
        const std::string value = equals == std::string::npos ? "" : DecodedValue(pair.substr(equals + 1));
        for (const FormField &formField : FormFields)
            if (name == formField.name)
                form.*formField.value = value;
        start = end + 1;
    }
    return form;
}

#endif
