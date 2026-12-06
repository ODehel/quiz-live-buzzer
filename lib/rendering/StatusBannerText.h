#ifndef STATUS_BANNER_TEXT_H
#define STATUS_BANNER_TEXT_H

#include <cstdint>
#include <string>
#include "ColoredText.h"
#include "EllipsizedText.h"
#include "TextMeasurer.h"

// Le texte du bandeau d'état d'une question de rapidité, sur une ligne (US-FW-012 CA-8 et CA-9, décision #115) : un nom, qui peut être tronqué,
// puis une partie fixe qui reste toujours entière (« a buzzé », avec son espace). Les largeurs sont celles du `TextMeasurer`, en pixels, à la taille de police donnée.
namespace StatusBannerText
{
    // La marge que `GfxScreen::DrawTextIn` retire de chaque côté de la ligne : 780 px utiles sur une dalle de 800 px.
    inline constexpr int Margin = 10;

    // Le nom seul est tronqué (`EllipsizedText`), dans la largeur de la ligne moins celle de la partie fixe : tronquer le texte entier ferait disparaître « a buzzé ».
    inline std::string FitName(const TextMeasurer &measurer, int size, const std::string &name, const std::string &fixedText, int panelWidth)
    {
        const int nameWidth = panelWidth - 2 * Margin - measurer.Width(fixedText, size);
        return EllipsizedText::Fit(measurer, size, name, nameWidth);
    }

    inline std::string Fit(const TextMeasurer &measurer, int size, const std::string &name, const std::string &fixedText, int panelWidth)
    {
        return FitName(measurer, size, name, fixedText, panelWidth) + fixedText;
    }

    // Le même texte en deux segments (décision #129 S3) : le nom tronqué dans `nameColor`, la partie fixe dans `textColor` ; sans nom (« À toi ! »), la partie fixe seule.
    inline ColoredText Colored(const TextMeasurer &measurer, int size, const std::string &name, const std::string &fixedText, int panelWidth, uint32_t nameColor, uint32_t textColor)
    {
        if (name.empty())
            return ColoredText{{fixedText, textColor}};
        return ColoredText{{FitName(measurer, size, name, fixedText, panelWidth), nameColor}, {fixedText, textColor}};
    }
}

#endif
