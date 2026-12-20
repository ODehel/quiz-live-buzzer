#ifndef CONTRAST_H
#define CONTRAST_H

#include <cmath>
#include <cstdint>

// Le rapport de contraste WCAG 2 entre deux couleurs RVB 888 (charte § 3 : « mesuré : encre sur la couleur 3 = 4,7 »), de 1 à 21, le même dans les deux sens.
namespace Contrast
{
    namespace detail
    {
        // La luminance relative d'une couleur : chaque canal sRGB linéarisé, pondéré par la sensibilité de l'oeil (WCAG 2, 1.4.3).
        inline double Luminance(uint32_t color)
        {
            auto linear = [](uint32_t channel)
            {
                const double value = static_cast<double>(channel) / 255.0;
                return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * linear((color >> 16) & 0xFF) + 0.7152 * linear((color >> 8) & 0xFF) + 0.0722 * linear(color & 0xFF);
        }
    }

    inline double Ratio(uint32_t first, uint32_t second)
    {
        const double a = detail::Luminance(first);
        const double b = detail::Luminance(second);
        return (std::fmax(a, b) + 0.05) / (std::fmin(a, b) + 0.05);
    }
}

#endif
