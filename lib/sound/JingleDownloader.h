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

// Télécharge un jingle (ou le son d'une question) en flux et rend ses échantillons à la sortie (US-FW-021 CA-12).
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
    HttpStream &httpStream;
    Clock &clock;
    CurrentTokenReader &tokenReader;
    SampleOutput &sampleOutput;
    const unsigned long timeoutMilliseconds;
    WavStreamDecoder decoder;
    // Le morceau lu à chaque tour : de taille fixe, jamais le fichier (CA-10, CA-12).
    static constexpr size_t bufferSize = 512;
    static constexpr int okStatus = 200;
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

    void Start(const std::string &url)
    {
        httpStream.Get(url, "Bearer " + tokenReader.CurrentToken());
        requestedAt = clock.NowMilliseconds();
        decoder = WavStreamDecoder{};
        soundStarted = false;
        status = Status::Playing;
    }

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
