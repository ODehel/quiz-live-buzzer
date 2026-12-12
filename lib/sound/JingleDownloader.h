#ifndef JINGLE_DOWNLOADER_H
#define JINGLE_DOWNLOADER_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "Clock.h"
#include "CurrentTokenReader.h"
#include "HttpStream.h"
#include "SampleOutput.h"
#include "WavStreamDecoder.h"

// Télécharge un jingle (ou le son d'une question) en flux et rend ses échantillons à la sortie, précédés de la fréquence lue
// dans l'en-tête (US-FW-021 CA-12 ; décisions #178 et #184).
// `Start` envoie le GET de l'`url` telle que reçue avec `Authorization: Bearer <jeton courant>`, lu à cet instant ; sans jeton
// accepté (jeton vide), aucun GET : `Failed` aussitôt, aucun flux ouvert donc aucun à fermer (constat 20, décision #181). `Advance`, à
// chaque tour de `loop()`, avance d'un pas sans bloquer (CA-10) : un morceau de 512 octets au plus, jamais plus que la sortie
// ne prend, passé au `WavStreamDecoder`. Fin de `data` ou de la réponse : `Ended` (ce qui est arrivé est gardé, constat 18).
// Réponse autre que `200`, fichier refusé, aucun échantillon rendu dans le délai injecté (10 s) après le GET, ou, le son
// commencé, aucun octet reçu pendant ce délai : `Failed`, sans relance (CA-8). Le flux est fermé dans tous ces cas, et à `Stop` (CA-6).
class JingleDownloader
{
public:
    enum class Status
    {
        Playing,
        Ended,
        Failed
    };

private:
    // Le morceau lu à chaque tour : de taille fixe, jamais le fichier (CA-10, CA-12).
    static constexpr size_t bufferSize = 512;
    static constexpr int okStatus = 200;

    HttpStream &httpStream;
    Clock &clock;
    CurrentTokenReader &tokenReader;
    SampleOutput &sampleOutput;
    const unsigned long timeoutMilliseconds;
    WavStreamDecoder decoder;
    uint8_t buffer[bufferSize] = {};
    Status status = Status::Ended;
    unsigned long requestedAt = 0;
    bool soundStarted = false;
    unsigned long lastByteAt = 0;

    void Close(Status outcome)
    {
        httpStream.Close();
        status = outcome;
    }

    // Pas plus d'octets que la sortie ne prend d'échantillons sans bloquer (CA-10), ni plus que le tampon.
    size_t ReadableBytes() const
    {
        const size_t freeSamples = sampleOutput.FreeSamples();
        return freeSamples < bufferSize / WavStreamDecoder::bytesPerSample ? freeSamples * WavStreamDecoder::bytesPerSample : bufferSize;
    }

    // Lit le morceau disponible et le décode ; termine sur un fichier refusé, à la fin de `data` ou de la réponse.
    void Receive(unsigned long now)
    {
        const size_t received = httpStream.Read(buffer, ReadableBytes());
        if (received > 0)
            lastByteAt = now;
        decoder.Feed(buffer, received, [this](int16_t sample)
                     {
                         if (!soundStarted)
                             sampleOutput.SetSampleRate(decoder.SampleRate());
                         sampleOutput.Write(sample);
                         soundStarted = true;
                     });
        if (httpStream.IsEnded())
            decoder.Finish();
        if (decoder.GetVerdict() == WavStreamDecoder::Verdict::Refused)
            Close(Status::Failed);
        else if (decoder.IsFinished())
            Close(Status::Ended);
    }

public:
    JingleDownloader(HttpStream &httpStream, Clock &clock, CurrentTokenReader &tokenReader, SampleOutput &sampleOutput, unsigned long timeoutMilliseconds)
        : httpStream(httpStream), clock(clock), tokenReader(tokenReader), sampleOutput(sampleOutput), timeoutMilliseconds(timeoutMilliseconds)
    {
    }

    // Lance le jingle de `url`, ou échoue aussitôt sans jeton accepté ; le précédent doit être fini ou arrêté.
    void Start(const std::string &url)
    {
        const std::string token = tokenReader.CurrentToken();
        if (token.empty())
        {
            status = Status::Failed;
            return;
        }
        requestedAt = clock.NowMilliseconds();
        httpStream.Get(url, "Bearer " + token);
        decoder = WavStreamDecoder{};
        soundStarted = false;
        status = Status::Playing;
    }

    // Un tour de `loop()`. Sans effet hors d'un jingle en cours.
    void Advance()
    {
        if (status != Status::Playing)
            return;
        const unsigned long now = clock.NowMilliseconds();
        const std::optional<int> response = httpStream.Status();
        if (response && *response != okStatus)
        {
            Close(Status::Failed);
            return;
        }
        if (response)
            Receive(now);
        // Sans premier son, le délai court depuis le GET ; le son commencé, depuis le dernier octet reçu (décision #178).
        const unsigned long waitingSince = soundStarted ? lastByteAt : requestedAt;
        if (status == Status::Playing && now - waitingSince >= timeoutMilliseconds)
            Close(Status::Failed);
    }

    // Coupe le jingle en cours (perte de liaison, file) ; sans effet s'il n'y en a pas.
    void Stop()
    {
        if (status == Status::Playing)
            Close(Status::Ended);
    }

    Status GetStatus() const
    {
        return status;
    }
};

#endif
