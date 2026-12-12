#ifndef HTTP_RESPONSE_READER_H
#define HTTP_RESPONSE_READER_H

#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <optional>
#include <string>

// Lit une réponse HTTP/1.1 reçue par morceaux (US-FW-021 CA-12), sans Arduino : l'adaptateur de `HttpStream` lui passe les
// octets lus sur la connexion.
class HttpResponseReader
{
public:
    // Le statut d'une réponse illisible, comme celui d'un serveur injoignable (contrat de `HttpStream::Status`).
    static constexpr int failedStatus = -1;

private:
    enum class Part
    {
        StatusLine,
        Headers,
        Body,
        Failed
    };

    Part part = Part::StatusLine;
    std::string line;
    int statusCode = 0;
    // Rien : sans `Content-Length`, le corps court jusqu'à la fermeture.
    std::optional<size_t> remainingBody;
    bool closed = false;
    // Un corps en `Transfer-Encoding` (`chunked`) n'est pas lu : la réponse est illisible.
    bool transferEncoded = false;

    // Le nom d'un en-tête, sans tenir compte de la casse (RFC 9110).
    void ReadHeader()
    {
        const size_t colon = line.find(':');
        std::string name = line.substr(0, colon);
        for (char &character : name)
            character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
        if (name == "content-length")
            remainingBody = std::stoul(line.substr(colon + 1));
        else if (name == "transfer-encoding")
            transferEncoded = true;
    }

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
            part = transferEncoded ? Part::Failed : Part::Body;
        else
            ReadHeader();
        line.clear();
    }

public:
    // Lit les octets reçus `bytes` ; rend le nombre d'octets du corps qu'ils portent.
    size_t Receive(uint8_t *bytes, size_t count)
    {
        size_t i = 0;
        for (; i < count && part != Part::Body && part != Part::Failed; ++i)
        {
            if (bytes[i] == '\n')
                ReadLine();
            else
                line.push_back(static_cast<char>(bytes[i]));
        }
        if (part != Part::Body)
            return 0;
        const size_t bodyBytes = remainingBody ? std::min(count - i, *remainingBody) : count - i;
        std::memmove(bytes, bytes + i, bodyBytes);
        if (remainingBody)
            *remainingBody -= bodyBytes;
        return bodyBytes;
    }

    // Rien tant que l'en-tête n'est pas fini ; puis le code de la ligne de statut, ou `failedStatus` si la réponse est illisible.
    std::optional<int> Status() const
    {
        if (part == Part::Failed)
            return failedStatus;
        if (part != Part::Body)
            return std::nullopt;
        return statusCode;
    }

    // La connexion est fermée : plus rien ne viendra.
    void OnConnectionClosed()
    {
        closed = true;
        if (part != Part::Body)
            part = Part::Failed;
    }

    // Vrai une fois lus tous les octets du corps annoncé, ou la connexion fermée : ce qui est arrivé est gardé (constat 18).
    bool IsEnded() const
    {
        return part == Part::Body && (remainingBody == size_t{0} || closed);
    }
};

#endif
