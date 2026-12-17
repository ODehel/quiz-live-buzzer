#ifndef CONFIGURATION_PAGE_H
#define CONFIGURATION_PAGE_H

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include "Clock.h"
#include "ConfigurationForm.h"
#include "ConfigurationStore.h"
#include "Restarter.h"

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
    Clock &clock;
    Restarter &restarter;
    // Le moment de l'enregistrement ; sans valeur tant que rien n'est enregistré.
    std::optional<unsigned long> savedAt;

    // Le temps laissé à la réponse pour partir avant le redémarrage (CA-16). Choisi, non mesuré (US-FW-022 constat 4).
    static constexpr unsigned long RestartDelayMilliseconds = 2000;

    // Une page entière autour de son contenu : UTF-8, à la largeur du téléphone, sans JavaScript (CA-14).
    static std::string Document(const std::string &content)
    {
        return "<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
               "<title>Configuration</title></head><body><h1>Configuration</h1>" +
               content + "</body></html>";
    }

    // Les cinq caractères qui changent le sens d'une valeur d'attribut ou d'un texte HTML (CA-14) ; tout autre octet passe tel quel.
    static std::string HtmlEscaped(const std::string &value)
    {
        std::string escaped;
        for (const char character : value)
        {
            switch (character)
            {
            case '&':
                escaped += "&amp;";
                break;
            case '<':
                escaped += "&lt;";
                break;
            case '>':
                escaped += "&gt;";
                break;
            case '"':
                escaped += "&quot;";
                break;
            case '\'':
                escaped += "&#39;";
                break;
            default:
                escaped += character;
            }
        }
        return escaped;
    }

    static std::string TextField(const char *name, const char *label, const std::string &value)
    {
        return std::string("<p><label for=\"") + name + "\">" + label + "</label><br><input type=\"text\" id=\"" + name + "\" name=\"" + name + "\" value=\"" + HtmlEscaped(value) +
               "\"></p>";
    }

    static std::string PasswordField(const char *name, const char *label)
    {
        return std::string("<p><label for=\"") + name + "\">" + label + "</label><br><input type=\"password\" id=\"" + name + "\" name=\"" + name + "\"></p>";
    }

public:
    ConfigurationPage(ConfigurationStore &store, Clock &clock, Restarter &restarter) : store(store), clock(clock), restarter(restarter)
    {
    }

    PageResponse Get()
    {
        const std::optional<BuzzerConfiguration> saved = store.LoadAsSaved();
        const BuzzerConfiguration shown = saved.value_or(BuzzerConfiguration{"", "", "", 3000, "", ""});
        return {200, Document(std::string(saved ? "<p>Un mot de passe laissé vide garde la valeur enregistrée.</p>" : "") + "<form method=\"post\" action=\"/\">" +
                         TextField("wifiSsid", "Nom du Wi-Fi", shown.wifiSsid) + PasswordField("wifiPassword", "Mot de passe du Wi-Fi") +
                         TextField("hubHost", "Adresse du hub", shown.hubHost) + TextField("hubPort", "Port du hub", std::to_string(shown.hubPort)) +
                         TextField("accountName", "Nom du compte", shown.accountName) + PasswordField("accountPassword", "Mot de passe du compte") +
                              "<p><button type=\"submit\">Enregistrer</button></p></form>")};
    }

    // Le formulaire envoyé (`application/x-www-form-urlencoded`) : sa taille annoncée, puis son corps, lu par `readBody` (CA-15, CA-16).
    PageResponse Post(size_t contentLength, const std::function<std::string()> &readBody)
    {
        (void)contentLength;
        const ConfigurationForm form = DecodedForm(readBody());
        store.Save(BuzzerConfiguration{form.wifiSsid, form.wifiPassword, form.hubHost, std::stoi(form.hubPort), form.accountName, form.accountPassword});
        savedAt = clock.NowMilliseconds();
        return {200, Document("<p>Enregistré, le buzzer redémarre</p>")};
    }

    // Appelé à chaque tour de boucle : redémarre le buzzer quand le délai après l'enregistrement est écoulé (CA-16).
    void Poll()
    {
        if (savedAt && clock.NowMilliseconds() - *savedAt >= RestartDelayMilliseconds)
            restarter.Restart();
    }
};

#endif
