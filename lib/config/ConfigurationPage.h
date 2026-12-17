#ifndef CONFIGURATION_PAGE_H
#define CONFIGURATION_PAGE_H

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>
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

    // La taille du formulaire envoyé, au plus, en octets (CA-15) : la même borne que la ligne d'en-tête du jingle (décision #185).
    static constexpr size_t MaxFormBytes = 1024;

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

    static std::string LengthMessage(const LengthBounds &bounds)
    {
        return "Entre " + std::to_string(bounds.minimum) + " et " + std::to_string(bounds.maximum) + " octets";
    }

    // Le message sous un champ fautif : ses bornes de CA-7.
    static std::string ErrorMessage(ConfigurationField field)
    {
        switch (field)
        {
        case ConfigurationField::WifiSsid:
            return LengthMessage(ConfigurationBounds::WifiSsid) + ".";
        case ConfigurationField::WifiPassword:
            return LengthMessage(ConfigurationBounds::WifiPassword) + ".";
        case ConfigurationField::HubHost:
            return LengthMessage(ConfigurationBounds::HubHost) + ", sans espace.";
        case ConfigurationField::HubPort:
            return "Un nombre entre " + std::to_string(ConfigurationBounds::HubPortMinimum) + " et " + std::to_string(ConfigurationBounds::HubPortMaximum) + ".";
        case ConfigurationField::AccountName:
            return LengthMessage(ConfigurationBounds::AccountName) + ".";
        case ConfigurationField::AccountPassword:
            return LengthMessage(ConfigurationBounds::AccountPassword) + ".";
        }
        return "";
    }

    // Le formulaire, avec les valeurs montrées (jamais les mots de passe) et un message sous chaque champ fautif (CA-14, CA-15).
    static PageResponse FormPage(const ConfigurationForm &shown, const std::vector<ConfigurationField> &invalidFields, bool hasSavedConfiguration)
    {
        std::string content = hasSavedConfiguration ? "<p>Un mot de passe laissé vide garde la valeur enregistrée.</p>" : "";
        content += "<form method=\"post\" action=\"/\">";
        for (const FormField &formField : FormFields)
        {
            const std::string name = formField.name;
            content += "<p><label for=\"" + name + "\">" + formField.label + "</label><br>";
            if (formField.isPassword)
                content += "<input type=\"password\" id=\"" + name + "\" name=\"" + name + "\">";
            else
                content += "<input type=\"text\" id=\"" + name + "\" name=\"" + name + "\" value=\"" + HtmlEscaped(shown.*formField.value) + "\">";
            if (std::find(invalidFields.begin(), invalidFields.end(), formField.field) != invalidFields.end())
                content += "<br><span class=\"error\">" + ErrorMessage(formField.field) + "</span>";
            content += "</p>";
        }
        content += "<p><button type=\"submit\">Enregistrer</button></p></form>";
        return {200, Document(content)};
    }

    // Le port saisi, fait de chiffres décimaux seuls ; tout autre texte, vide, ou au-delà de 65535 vaut 0, hors bornes (CA-7).
    static int PortFrom(const std::string &typed)
    {
        int port = 0;
        for (const char character : typed)
        {
            if (character < '0' || character > '9')
                return 0;
            port = port * 10 + (character - '0');
            if (port > ConfigurationBounds::HubPortMaximum)
                return 0;
        }
        return port;
    }

    // Un mot de passe laissé vide vaut l'enregistré seulement si son identifiant (SSID, nom du compte) est inchangé (CA-15) ;
    // sinon il reste vide, donc fautif.
    static std::string PasswordToSave(const std::string &typedPassword, const std::string &typedIdentifier, const std::optional<BuzzerConfiguration> &saved,
                                      std::string BuzzerConfiguration::*password, std::string BuzzerConfiguration::*identifier)
    {
        if (typedPassword.empty() && saved && (*saved).*identifier == typedIdentifier)
            return (*saved).*password;
        return typedPassword;
    }

public:
    ConfigurationPage(ConfigurationStore &store, Clock &clock, Restarter &restarter) : store(store), clock(clock), restarter(restarter)
    {
    }

    // Le formulaire, pré-rempli depuis la configuration enregistrée, même invalide, sans les mots de passe ; sans elle, vide, port 3000 (CA-14).
    PageResponse Get()
    {
        const std::optional<BuzzerConfiguration> saved = store.LoadAsSaved();
        const ConfigurationForm shown = saved ? ConfigurationForm{saved->wifiSsid, "", saved->hubHost, std::to_string(saved->hubPort), saved->accountName, ""}
                                              : ConfigurationForm{"", "", "", "3000", "", ""};
        return FormPage(shown, {}, saved.has_value());
    }

    // Le formulaire envoyé (`application/x-www-form-urlencoded`) : sa taille annoncée, puis son corps, lu par `readBody` (CA-15, CA-16).
    PageResponse Post(size_t contentLength, const std::function<std::string()> &readBody)
    {
        if (contentLength > MaxFormBytes)
            return {413, Document("<p>Formulaire trop long : " + std::to_string(MaxFormBytes) + " octets au plus.</p>")};
        const ConfigurationForm form = DecodedForm(readBody());
        const std::optional<BuzzerConfiguration> saved = store.LoadAsSaved();
        const BuzzerConfiguration configuration{form.wifiSsid,
                                                PasswordToSave(form.wifiPassword, form.wifiSsid, saved, &BuzzerConfiguration::wifiPassword, &BuzzerConfiguration::wifiSsid),
                                                form.hubHost,
                                                PortFrom(form.hubPort),
                                                form.accountName,
                                                PasswordToSave(form.accountPassword, form.accountName, saved, &BuzzerConfiguration::accountPassword, &BuzzerConfiguration::accountName)};
        const std::vector<ConfigurationField> invalidFields = InvalidFields(configuration);
        if (!invalidFields.empty())
            return FormPage(form, invalidFields, saved.has_value());
        store.Save(configuration);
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
