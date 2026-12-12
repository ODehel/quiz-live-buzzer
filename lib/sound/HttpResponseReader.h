#ifndef HTTP_RESPONSE_READER_H
#define HTTP_RESPONSE_READER_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

// Lit une réponse HTTP/1.1 reçue par morceaux (US-FW-021 CA-12), sans Arduino : l'adaptateur de `HttpStream` lui passe les
// octets lus sur la connexion.
class HttpResponseReader
{
private:
    enum class Part
    {
        StatusLine,
        Headers,
        Body
    };

    Part part = Part::StatusLine;
    std::string line;
    int statusCode = 0;

    void ReadLine()
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (part == Part::StatusLine)
        {
            statusCode = std::stoi(line.substr(9, 3));
            part = Part::Headers;
        }
        else if (line.empty())
            part = Part::Body;
        line.clear();
    }

public:
    // Lit les octets reçus `bytes` ; rend le nombre d'octets du corps qu'ils portent.
    size_t Receive(uint8_t *bytes, size_t count)
    {
        for (size_t i = 0; i < count && part != Part::Body; ++i)
        {
            if (bytes[i] == '\n')
                ReadLine();
            else
                line.push_back(static_cast<char>(bytes[i]));
        }
        return 0;
    }

    // Rien tant que l'en-tête n'est pas fini ; puis le code de la ligne de statut.
    std::optional<int> Status() const
    {
        if (part != Part::Body)
            return std::nullopt;
        return statusCode;
    }
};

#endif
