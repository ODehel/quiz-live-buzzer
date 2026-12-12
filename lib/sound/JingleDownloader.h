#ifndef JINGLE_DOWNLOADER_H
#define JINGLE_DOWNLOADER_H

#include <string>
#include "Clock.h"
#include "CurrentTokenReader.h"
#include "HttpStream.h"
#include "SampleOutput.h"

// Télécharge un jingle (ou le son d'une question) en flux et rend ses échantillons à la sortie (US-FW-021 CA-12).
class JingleDownloader
{
private:
    HttpStream &httpStream;
    Clock &clock;
    CurrentTokenReader &tokenReader;
    SampleOutput &sampleOutput;
    const unsigned long timeoutMilliseconds;

public:
    JingleDownloader(HttpStream &httpStream, Clock &clock, CurrentTokenReader &tokenReader, SampleOutput &sampleOutput, unsigned long timeoutMilliseconds)
        : httpStream(httpStream), clock(clock), tokenReader(tokenReader), sampleOutput(sampleOutput), timeoutMilliseconds(timeoutMilliseconds)
    {
    }

    void Start(const std::string &url)
    {
        httpStream.Get(url, "Bearer " + tokenReader.CurrentToken());
    }

    void Advance()
    {
    }
};

#endif
