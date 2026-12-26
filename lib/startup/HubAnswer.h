#ifndef HUB_ANSWER_H
#define HUB_ANSWER_H

#include <ArduinoJson.h>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "DiscoverySocket.h"
#include "HubAddress.h"

// Lit un texte pour ArduinoJson et retient où il s'est arrêté : `deserializeJson` ne lit rien après l'objet et ne dit pas ce qui le suit.
class ConsumedTextReader
{
private:
    const std::string &text;
    size_t position = 0;

public:
    explicit ConsumedTextReader(const std::string &text) : text(text)
    {
    }

    // `read` et `readBytes` : les noms qu'ArduinoJson appelle sur un lecteur.
    int read()
    {
        return position < text.size() ? static_cast<unsigned char>(text[position++]) : -1;
    }

    size_t readBytes(char *buffer, size_t length)
    {
        const size_t copied = text.copy(buffer, length, position);
        position += copied;
        return copied;
    }

    bool HasOnlyBlanksLeft() const
    {
        return text.find_first_not_of(" \t\r\n", position) == std::string::npos;
    }
};

// L'adresse du hub dans un paquet reçu (US-FW-023 CA-3) : un seul objet JSON, blancs permis autour, 128 octets au plus, `service` exact et `port` entier de 1 à 65535 ;
// les autres clés sont ignorées. Tout autre paquet : sans valeur (CA-4). Le hub n'écrit pas son adresse : c'est celle qui a envoyé le paquet.
inline std::optional<HubAddress> HubAddressIn(const Datagram &datagram)
{
    constexpr size_t MaxBytes = 128;
    if (datagram.content.size() > MaxBytes)
        return std::nullopt;
    JsonDocument document;
    ConsumedTextReader reader{datagram.content};
    if (deserializeJson(document, reader) || !reader.HasOnlyBlanksLeft())
        return std::nullopt;
    // Sur 16 bits non signés, `is` refuse un port négatif, de plus de 65535 ou à virgule.
    if (document["service"] != "buzzolive-hub" || !document["port"].is<uint16_t>() || document["port"] == 0)
        return std::nullopt;
    return HubAddress{datagram.sourceAddress, document["port"].as<uint16_t>()};
}

#endif
