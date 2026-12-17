#ifndef CONFIGURATION_PAGE_H
#define CONFIGURATION_PAGE_H

#include <optional>
#include <string>
#include "ConfigurationStore.h"

// Une réponse de la page de configuration : le statut HTTP et la page HTML.
struct PageResponse
{
    int status{};
    std::string html;
};

// La page de configuration du buzzer (US-FW-022 CA-14 à CA-16).
class ConfigurationPage
{
private:
    ConfigurationStore &store;

    static std::string TextField(const char *name, const char *label, const std::string &value)
    {
        return std::string("<p><label for=\"") + name + "\">" + label + "</label><br><input type=\"text\" id=\"" + name + "\" name=\"" + name + "\" value=\"" + value +
               "\"></p>";
    }

    static std::string PasswordField(const char *name, const char *label)
    {
        return std::string("<p><label for=\"") + name + "\">" + label + "</label><br><input type=\"password\" id=\"" + name + "\" name=\"" + name + "\"></p>";
    }

public:
    explicit ConfigurationPage(ConfigurationStore &store) : store(store)
    {
    }

    PageResponse Get()
    {
        const std::optional<BuzzerConfiguration> saved = store.LoadAsSaved();
        const BuzzerConfiguration shown = saved.value_or(BuzzerConfiguration{"", "", "", 3000, "", ""});
        return {200, "<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
                     "<title>Configuration</title></head><body><h1>Configuration</h1>" +
                         std::string(saved ? "<p>Un mot de passe laissé vide garde la valeur enregistrée.</p>" : "") + "<form method=\"post\" action=\"/\">" +
                         TextField("wifiSsid", "Nom du Wi-Fi", shown.wifiSsid) + PasswordField("wifiPassword", "Mot de passe du Wi-Fi") +
                         TextField("hubHost", "Adresse du hub", shown.hubHost) + TextField("hubPort", "Port du hub", std::to_string(shown.hubPort)) +
                         TextField("accountName", "Nom du compte", shown.accountName) + PasswordField("accountPassword", "Mot de passe du compte") +
                         "<p><button type=\"submit\">Enregistrer</button></p></form></body></html>"};
    }
};

#endif
