#ifndef DECIMAL_NUMBER_H
#define DECIMAL_NUMBER_H

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <string>

// Un nombre décimal écrit dans un texte HTTP (port d'une `url`, `Content-Length`), sans exception ni dépassement.
namespace DecimalNumber
{
    // La valeur de `text` s'il n'a que des chiffres, `maxDigits` au plus (neuf tiennent dans 32 bits) ; rien sinon.
    inline std::optional<unsigned long> Of(const std::string &text, size_t maxDigits)
    {
        const bool isNumber = !text.empty() && text.size() <= maxDigits &&
                              std::all_of(text.begin(), text.end(), [](char character)
                                          { return std::isdigit(static_cast<unsigned char>(character)) != 0; });
        if (!isNumber)
            return std::nullopt;
        return std::strtoul(text.c_str(), nullptr, 10);
    }
}

#endif
