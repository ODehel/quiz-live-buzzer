#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "HttpResponseReader.h"

namespace
{
using Bytes = std::vector<uint8_t>;

Bytes BytesOf(const std::string &text)
{
    return Bytes(text.begin(), text.end());
}

// Passe `response` au lecteur en morceaux de `pieceSize` octets, comme l'adaptateur les lit, et rend le corps qu'il en extrait.
std::string ReceiveInPieces(HttpResponseReader &reader, const std::string &response, size_t pieceSize)
{
    std::string body;
    for (size_t offset = 0; offset < response.size(); offset += pieceSize)
    {
        Bytes piece = BytesOf(response.substr(offset, pieceSize));
        const size_t bodyBytes = reader.Receive(piece.data(), piece.size());
        body.append(piece.begin(), piece.begin() + static_cast<std::ptrdiff_t>(bodyBytes));
    }
    return body;
}

std::string ReceiveAtOnce(HttpResponseReader &reader, const std::string &response)
{
    return ReceiveInPieces(reader, response, response.size());
}

class HttpResponseReaderTest : public ::testing::Test
{
protected:
    HttpResponseReader reader;
};

class HeaderNameCaseTest : public ::testing::TestWithParam<std::string>
{
protected:
    HttpResponseReader reader;
};

class StatusCodeTest : public ::testing::TestWithParam<int>
{
protected:
    HttpResponseReader reader;
};
}

// US-FW-021 CA-12 : le statut de la réponse est celui de sa ligne de statut, rendu tel quel au téléchargeur.
TEST_P(StatusCodeTest, IsReadFromTheStatusLine)
{
    ReceiveAtOnce(reader, "HTTP/1.1 " + std::to_string(GetParam()) + " Reason\r\nContent-Length: 0\r\n\r\n");

    EXPECT_EQ(reader.Status(), std::optional<int>(GetParam()));
}

INSTANTIATE_TEST_SUITE_P(OkAndRefused, StatusCodeTest, ::testing::Values(200, 401, 404, 500));

// US-FW-021 CA-12 : le corps ne se lit qu'une fois les en-têtes connus ; le statut attend donc la ligne vide qui les termine.
TEST_F(HttpResponseReaderTest, GivesNoStatusBeforeTheBlankLineThatEndsTheHead)
{
    ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 3\r\n");

    EXPECT_EQ(reader.Status(), std::nullopt);
}

// US-FW-021 CA-12 : les octets du corps annoncé par `Content-Length` sont rendus tels quels, l'en-tête retiré, et la réponse
// est finie une fois tous lus.
TEST_F(HttpResponseReaderTest, GivesTheBodyAnnouncedByTheContentLengthAndEndsAfterIt)
{
    const std::string body = ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nRIFF");

    EXPECT_EQ(body, "RIFF");
    EXPECT_TRUE(reader.IsEnded());
}

// US-FW-021 CA-12 : le nom d'un en-tête se lit sans tenir compte de la casse (RFC 9110) ; le hub (Fastify) l'écrit en minuscules.
TEST_P(HeaderNameCaseTest, ReadsTheContentLengthWhateverTheCaseOfItsName)
{
    const std::string body = ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\n" + GetParam() + ": 4\r\n\r\nRIFF");

    EXPECT_EQ(body, "RIFF");
    EXPECT_TRUE(reader.IsEnded());
}

INSTANTIATE_TEST_SUITE_P(LowerUpperAndMixed, HeaderNameCaseTest, ::testing::Values("content-length", "CONTENT-LENGTH", "Content-Length", "cOnTeNt-LeNgTh"));

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
