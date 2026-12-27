#ifndef JINGLE_DOWNLOADER_FIXTURE_H
#define JINGLE_DOWNLOADER_FIXTURE_H

#include <gtest/gtest.h>

#include <string>
#include "JingleDownloadFakes.h"
#include "JingleDownloader.h"
#include "LoginFakes.h"

// Le téléchargeur de jingle sur ses faux ports, partagé par les suites du téléchargeur et du lecteur de son (US-FW-021).
namespace jingledownload
{
// US-FW-021 CA-8 et CA-12 : le délai de 10 s, tel que la racine de composition le donnera.
constexpr unsigned long TimeoutMilliseconds = 10000;
inline const std::string JingleUrl = "https://192.168.1.183:3000/uploads/sounds/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f70.wav";
inline const std::string AcceptedToken = "eyJ.accepted.token";

// Par défaut, le hub a déjà accepté un jeton : un jingle peut être demandé (US-FW-021 CA-12, constat 20).
class JingleDownloaderFixture : public ::testing::Test
{
protected:
    FakeHttpStream http;
    FakeClock clock;
    FakeCurrentTokenReader tokenReader;
    FakeSampleOutput output;
    JingleDownloader downloader{http, clock, tokenReader, output, TimeoutMilliseconds};

    JingleDownloaderFixture()
    {
        tokenReader.token = AcceptedToken;
    }
};
}

#endif
