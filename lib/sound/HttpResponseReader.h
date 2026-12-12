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
    std::string line;
    std::optional<int> status;

    void ReadStatusLine()
    {
        status = std::stoi(line.substr(9, 3));
    }

public:
    // Lit les octets reçus `bytes` ; rend le nombre d'octets du corps qu'ils portent.
    size_t Receive(uint8_t *bytes, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
        {
            if (status)
                break;
            if (bytes[i] == '\n')
                ReadStatusLine();
            else
                line.push_back(static_cast<char>(bytes[i]));
        }
        return 0;
    }

    // Rien tant que l'en-tête n'est pas fini ; puis le code de la ligne de statut.
    std::optional<int> Status() const
    {
        return status;
    }
};

#endif
