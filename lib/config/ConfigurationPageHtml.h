#ifndef CONFIGURATION_PAGE_HTML_H
#define CONFIGURATION_PAGE_HTML_H

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>
#include "ConfigurationForm.h"
#include "ConfigurationValidation.h"

// Le HTML de la page de configuration (US-FW-022 CA-14 à CA-16) : sans JavaScript, chaque valeur montrée échappée.
namespace ConfigurationPageHtml
{
    // Une page entière autour de son contenu : UTF-8, à la largeur du téléphone, sans JavaScript (CA-14).
    inline std::string Document(const std::string &content)
    {
        return "<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
               "<title>Configuration</title></head><body><h1>Configuration</h1>" +
               content + "</body></html>";
    }

    // Les cinq caractères qui changent le sens d'une valeur d'attribut ou d'un texte HTML (CA-14) ; tout autre octet passe tel quel.
    inline std::string HtmlEscaped(const std::string &value)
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

    inline std::string LengthMessage(const LengthBounds &bounds)
    {
        return "Entre " + std::to_string(bounds.minimum) + " et " + std::to_string(bounds.maximum) + " octets";
    }

    // Le message sous un champ fautif : ses bornes de CA-7.
    inline std::string ErrorMessage(ConfigurationField field)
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
    inline std::string FormPage(const ConfigurationForm &shown, const std::vector<ConfigurationField> &invalidFields, bool hasSavedConfiguration)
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
        return Document(content);
    }

    inline std::string SavedPage()
    {
        return Document("<p>Enregistré, le buzzer redémarre</p>");
    }

    inline std::string TooLongFormPage(size_t maxFormBytes)
    {
        return Document("<p>Formulaire trop long : " + std::to_string(maxFormBytes) + " octets au plus.</p>");
    }
}

#endif
