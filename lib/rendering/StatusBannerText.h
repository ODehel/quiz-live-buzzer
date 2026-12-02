#ifndef STATUS_BANNER_TEXT_H
#define STATUS_BANNER_TEXT_H

#include <string>
#include "TextMeasurer.h"

// Le texte du bandeau d'état d'une question de rapidité, sur une ligne (US-FW-012 CA-8 et CA-9, décision #115) : un nom, qui peut être tronqué,
// puis une partie fixe qui reste toujours entière (« a buzzé », avec son espace).
namespace StatusBannerText
{
    inline std::string Fit(const TextMeasurer &, int, const std::string &name, const std::string &fixedText, int)
    {
        return name + fixedText;
    }
}

#endif
