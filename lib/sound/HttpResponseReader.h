#ifndef HTTP_RESPONSE_READER_H
#define HTTP_RESPONSE_READER_H

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include "DecimalNumber.h"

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
    static constexpr size_t statusCodeDigits = 3;
    // Plafond d'une ligne de statut ou d'en-tête, CR final non compté : au-delà, la réponse est illisible et rien n'est plus gardé.
    static constexpr size_t maxLineBytes = 1024;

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

    static std::string Trimmed(const std::string &text)
    {
        const size_t first = text.find_first_not_of(" \t");
        if (first == std::string::npos)
            return "";
        return text.substr(first, text.find_last_not_of(" \t") - first + 1);
    }

    // « HTTP/1.x SSS raison » : le code aux colonnes 9 à 11, la raison facultative.
    void ReadStatusLine()
    {
        constexpr size_t codeStart = 9;
        constexpr size_t codeEnd = codeStart + statusCodeDigits;
        const std::optional<unsigned long> code = line.size() >= codeEnd ? DecimalNumber::Of(line.substr(codeStart, statusCodeDigits), statusCodeDigits) : std::nullopt;
        const bool readable = code && line.compare(0, 7, "HTTP/1.") == 0 && line[codeStart - 1] == ' ' && (line.size() == codeEnd || line[codeEnd] == ' ');
        if (!readable)
        {
            part = Part::Failed;
            return;
        }
        statusCode = static_cast<int>(*code);
        part = Part::Headers;
    }

    void ReadContentLength(const std::string &value)
    {
        const std::optional<unsigned long> length = DecimalNumber::Of(value, maxContentLengthDigits);
        if (length)
            remainingBody = static_cast<size_t>(*length);
        else
            part = Part::Failed;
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
        if (name == "content-length")
            ReadContentLength(Trimmed(line.substr(colon + 1)));
        else if (name == "transfer-encoding")
            transferEncoded = true;
    }

    // Le CR qui précède le LF n'est pas compté : il peut suivre une ligne déjà pleine.
    void Append(char character)
    {
        const bool fitsTheLine = line.size() < maxLineBytes || (character == '\r' && line.size() == maxLineBytes);
        if (fitsTheLine)
            line.push_back(character);
        else
            part = Part::Failed;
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
                Append(static_cast<char>(bytes[i]));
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

    // Vrai si le corps est entier : tous les octets annoncés par `Content-Length` sont arrivés, ou aucune longueur n'était annoncée (la fermeture marque alors la fin). Une connexion fermée avant
    // la fin du corps annoncé n'est pas complète (US-FW-020 CA-8) ; un jingle, lui, joue ce qui est arrivé (constat 18).
    bool IsComplete() const
    {
        return part == Part::Body && (!remainingBody || *remainingBody == size_t{0});
    }

    // Vrai une fois lus tous les octets du corps annoncé, ou la connexion fermée : ce qui est arrivé est gardé (constat 18).
    bool IsEnded() const
    {
        return part == Part::Body && (remainingBody == size_t{0} || closed);
    }
};

#endif
