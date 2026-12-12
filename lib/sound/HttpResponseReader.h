#ifndef HTTP_RESPONSE_READER_H
#define HTTP_RESPONSE_READER_H

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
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
    // Neuf chiffres tiennent dans un `size_t` de 32 bits ; le hub plafonne les fichiers à 10 Mio (US-017 CA-8).
    static constexpr size_t maxContentLengthDigits = 9;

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

    static bool IsNumber(const std::string &text, size_t maxDigits)
    {
        return !text.empty() && text.size() <= maxDigits &&
               std::all_of(text.begin(), text.end(), [](char character)
                           { return std::isdigit(static_cast<unsigned char>(character)) != 0; });
    }

    static std::string Trimmed(const std::string &text)
    {
        const size_t first = text.find_first_not_of(" \t");
        if (first == std::string::npos)
            return "";
        return text.substr(first, text.find_last_not_of(" \t") - first + 1);
    }

    // « HTTP/1.x SSS raison », la raison étant facultative.
    void ReadStatusLine()
    {
        const bool readable = line.size() >= 12 && line.compare(0, 7, "HTTP/1.") == 0 && line[8] == ' ' && IsNumber(line.substr(9, 3), 3) &&
                              (line.size() == 12 || line[12] == ' ');
        if (!readable)
        {
            part = Part::Failed;
            return;
        }
        statusCode = std::atoi(line.substr(9, 3).c_str());
        part = Part::Headers;
    }

    // Le nom d'un en-tête se lit sans tenir compte de la casse (RFC 9110).
    void ReadHeader()
    {
        const size_t colon = line.find(':');
        if (colon == std::string::npos)
        {
            part = Part::Failed;
            return;
        }
        std::string name = line.substr(0, colon);
        for (char &character : name)
            character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
        const std::string value = Trimmed(line.substr(colon + 1));
        if (name == "content-length" && IsNumber(value, maxContentLengthDigits))
            remainingBody = static_cast<size_t>(std::atol(value.c_str()));
        else if (name == "content-length")
            part = Part::Failed;
        else if (name == "transfer-encoding")
            transferEncoded = true;
    }

    void ReadLine()
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (part == Part::StatusLine)
            ReadStatusLine();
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
