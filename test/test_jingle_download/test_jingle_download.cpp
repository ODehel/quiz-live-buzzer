#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>
#include "../mocks/JingleDownloadFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/WavFiles.h"
#include "JingleDownloader.h"

namespace
{
using namespace wavfiles;
using Samples = std::vector<int16_t>;

// US-FW-021 CA-8 et CA-12 : le délai de 10 s, tel que la racine de composition le donnera.
constexpr unsigned long TimeoutMilliseconds = 10000;
const std::string JingleUrl = "http://192.168.1.183:3000/uploads/sounds/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f70.wav";

class JingleDownloaderTest : public ::testing::Test
{
protected:
    FakeHttpStream http;
    FakeClock clock;
    FakeCurrentTokenReader tokenReader;
    FakeSampleOutput output;
    JingleDownloader downloader{http, clock, tokenReader, output, TimeoutMilliseconds};
};
}

// US-FW-021 CA-12 : le jingle est demandé par un GET de l'`url` telle que reçue, avec le jeton courant du buzzer.
TEST_F(JingleDownloaderTest, RequestsTheUrlAsReceivedWithTheCurrentToken)
{
    tokenReader.token = "eyJ.current.token";

    downloader.Start(JingleUrl);

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].url, JingleUrl);
    EXPECT_EQ(http.requests[0].authorization, "Bearer eyJ.current.token");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
