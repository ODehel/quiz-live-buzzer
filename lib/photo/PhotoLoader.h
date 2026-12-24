#ifndef PHOTO_LOADER_H
#define PHOTO_LOADER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include "Clock.h"
#include "CurrentTokenReader.h"
#include "HttpStream.h"
#include "JpegHeader.h"
#include "PhotoBuffer.h"
#include "PhotoDisplay.h"
#include "PhotoRequests.h"

// Télécharge la photo d'une question en flux et la montre une fois entière (US-FW-020 CA-8, CA-9 ; choix d'Olivier du 2026-12-24 : plafond de 1 Mo).
// `Request` envoie le GET de l'`url` telle que reçue avec `Authorization: Bearer <jeton courant>` ; sans jeton accepté (jeton vide), aucun GET. `Advance`, à chaque tour de `loop()`,
// range ce qui est arrivé dans le tampon sans jamais attendre (CA-9) ; à la fin de la réponse, il lit la taille dans l'en-tête du JPEG et le passe à l'écran. La photo n'est dessinée
// qu'une fois entière : un fichier de plus de `maxBytes`, une réponse autre que `200`, un fichier qui n'est pas un JPEG baseline, ou `timeoutMilliseconds` écoulées depuis le GET
// l'abandonnent, sans nouvel essai, sans message, l'écran d'attente reste (CA-8). `Cancel` abandonne aussi, quand un autre écran remplace l'attente ; le flux est alors fermé et le tampon rendu.
class PhotoLoader : public PhotoRequests
{
private:
    // Le morceau lu à chaque lecture, et le nombre de lectures d'un tour : la boucle reste libre pour le WebSocket.
    static constexpr size_t chunkSize = 1024;
    static constexpr size_t maxChunksPerTurn = 16;
    static constexpr int okStatus = 200;

    HttpStream &httpStream;
    Clock &clock;
    CurrentTokenReader &tokenReader;
    PhotoBuffer &buffer;
    PhotoDisplay &display;
    const unsigned long timeoutMilliseconds;
    const size_t maxBytes;
    uint8_t chunk[chunkSize] = {};
    bool loading = false;
    unsigned long requestedAt = 0;

    void GiveUp()
    {
        httpStream.Close();
        buffer.Release();
        loading = false;
    }

    // Lit ce qui est arrivé, dans la limite d'un tour ; faux si le fichier doit être abandonné.
    bool Receive()
    {
        for (size_t reads = 0; reads < maxChunksPerTurn; reads++)
        {
            const size_t received = httpStream.Read(chunk, chunkSize);
            if (received == 0)
                return true;
            if (buffer.Size() + received > maxBytes || !buffer.Append(chunk, received))
                return false;
        }
        return true;
    }

    // Le fichier est entier : il est montré s'il est lisible, puis le tampon est rendu.
    void Finish()
    {
        const std::optional<JpegSize> size = JpegHeader::SizeOf(buffer.Data(), buffer.Size());
        if (size)
            display.ShowPhoto(buffer.Data(), buffer.Size(), *size);
        GiveUp();
    }

public:
    PhotoLoader(HttpStream &httpStream, Clock &clock, CurrentTokenReader &tokenReader, PhotoBuffer &buffer, PhotoDisplay &display, unsigned long timeoutMilliseconds, size_t maxBytes)
        : httpStream(httpStream), clock(clock), tokenReader(tokenReader), buffer(buffer), display(display), timeoutMilliseconds(timeoutMilliseconds), maxBytes(maxBytes)
    {
    }

    void Request(const std::string &url) override
    {
        Cancel();
        const std::string token = tokenReader.CurrentToken();
        if (token.empty())
            return;
        buffer.Reset();
        requestedAt = clock.NowMilliseconds();
        httpStream.Get(url, "Bearer " + token);
        loading = true;
    }

    void Cancel() override
    {
        if (loading)
            GiveUp();
    }

    // Un tour de `loop()`. Sans effet hors d'un chargement en cours.
    void Advance()
    {
        if (!loading)
            return;
        const std::optional<int> response = httpStream.Status();
        if (response && *response != okStatus)
        {
            GiveUp();
            return;
        }
        if (response && !Receive())
        {
            GiveUp();
            return;
        }
        if (response && httpStream.IsEnded())
        {
            // Une réponse coupée (connexion fermée avant la fin du corps annoncé) n'est jamais montrée, même si son début est un JPEG lisible (CA-8).
            if (httpStream.IsComplete())
                Finish();
            else
                GiveUp();
            return;
        }
        if (clock.NowMilliseconds() - requestedAt >= timeoutMilliseconds)
            GiveUp();
    }
};

#endif
