#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <vector>
#include "HttpGetRequest.h"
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

class HeaderNameCaseTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<std::string>
{
};

// Une réponse de jingle : l'en-tête que le hub envoie (Fastify, `reply.send(Buffer)`) et un corps de 12 octets, dont une ligne
// vide qui n'est pas un en-tête.
const std::string JingleBody = "RIFF\r\n\r\nWAVE";
const std::string JingleResponse = "HTTP/1.1 200 OK\r\ncontent-type: audio/wav\r\ncontent-length: 12\r\nDate: Sat, 12 Dec 2026 10:00:00 GMT\r\n"
                                   "Connection: close\r\n\r\n" +
                                   JingleBody;

class PieceSizeTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<size_t>
{
};

class ConnectionClosedInTheHeadTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<std::string>
{
};

class TransferEncodingTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<std::string>
{
};

class UnreadableHeadTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<std::string>
{
};

class ReadableHeadTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<std::string>
{
};

class RefusedUrlTest : public ::testing::TestWithParam<std::string>
{
};

class PortBoundTest : public ::testing::TestWithParam<uint16_t>
{
};

// Le type d'un paramètre de test ne doit pas être à liaison interne (`-Werror=subobject-linkage`) : un booléen, pas une énumération.
constexpr bool StatusLine = true;
constexpr bool HeaderLine = false;

// La ligne de statut ou l'en-tête à tester, `lineBytes` octets suivis de `lineEnd`, puis de ce qu'il faut pour finir une réponse
// lisible de corps « RIFF » : seule la longueur de la ligne décide si la réponse l'est.
std::string ResponseWithALineEndedBy(bool statusLine, size_t lineBytes, const std::string &lineEnd)
{
    const std::string end = "\r\n";
    const std::string status = "HTTP/1.1 200 ";
    const std::string header = "X-Padding: ";
    if (statusLine)
        return status + std::string(lineBytes - status.size(), 'a') + lineEnd + "Content-Length: 4" + end + end + "RIFF";
    return status + end + header + std::string(lineBytes - header.size(), 'a') + lineEnd + "Content-Length: 4" + end + end + "RIFF";
}

std::string ResponseWithALineOf(bool statusLine, size_t lineBytes, bool withCarriageReturn)
{
    return ResponseWithALineEndedBy(statusLine, lineBytes, withCarriageReturn ? "\r\n" : "\n");
}

constexpr size_t MaxLineBytes = 1024;

using LongLineParam = std::tuple<bool, bool, size_t>;

class LongLineTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<LongLineParam>
{
protected:
    // La réponse est passée en entier quand la taille des morceaux est 0.
    std::string Receive(const std::string &response)
    {
        const size_t pieceSize = std::get<2>(GetParam());
        return ReceiveInPieces(reader, response, pieceSize == 0 ? response.size() : pieceSize);
    }
};

class StatusCodeTest : public HttpResponseReaderTest, public ::testing::WithParamInterface<int>
{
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

// US-FW-021 CA-12 : tant que des octets annoncés manquent, la réponse n'est pas finie : le téléchargeur attend la suite.
TEST_F(HttpResponseReaderTest, IsNotEndedWhileAnnouncedBytesAreMissing)
{
    ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nRIF");

    EXPECT_FALSE(reader.IsEnded());
}

// US-FW-021 CA-12 et constat 18 : une réponse coupée avant la taille annoncée finit à la fermeture de la connexion ; ce qui est
// arrivé est gardé.
TEST_F(HttpResponseReaderTest, EndsAtTheClosingWhenCutBeforeTheAnnouncedLengthAndKeepsWhatArrived)
{
    const std::string body = ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nRIF");

    reader.OnConnectionClosed();

    EXPECT_EQ(body, "RIF");
    EXPECT_EQ(reader.Status(), std::optional<int>(200));
    EXPECT_TRUE(reader.IsEnded());
}

// US-FW-020 CA-8 : une réponse coupée par la fermeture est finie mais pas entière ; une photo coupée n'est jamais montrée.
TEST_F(HttpResponseReaderTest, IsNotCompleteWhenCutBeforeTheAnnouncedLength)
{
    ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nRIF");
    reader.OnConnectionClosed();

    EXPECT_TRUE(reader.IsEnded());
    EXPECT_FALSE(reader.IsComplete());
}

TEST_F(HttpResponseReaderTest, IsCompleteOnceTheAnnouncedLengthHasArrived)
{
    ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nRIFF");

    EXPECT_TRUE(reader.IsComplete());
}

TEST_F(HttpResponseReaderTest, IsNotCompleteBeforeTheEndOfTheHeader)
{
    ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n");

    EXPECT_FALSE(reader.IsComplete());
}

TEST_F(HttpResponseReaderTest, IsCompleteAtTheClosingWhenNoLengthWasAnnounced)
{
    ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nRIFF");
    reader.OnConnectionClosed();

    EXPECT_TRUE(reader.IsComplete());
}

// US-FW-021 CA-12 : sans `Content-Length`, le corps court jusqu'à la fermeture de la connexion (la requête demande
// `Connection: close`) ; la réponse n'est finie qu'à la fermeture.
TEST_F(HttpResponseReaderTest, GivesABodyWithoutContentLengthUntilTheClosing)
{
    std::string body = ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nRIFF");
    body += ReceiveAtOnce(reader, "WAVE");
    const bool endedBeforeTheClosing = reader.IsEnded();

    reader.OnConnectionClosed();

    EXPECT_EQ(body, "RIFFWAVE");
    EXPECT_FALSE(endedBeforeTheClosing);
    EXPECT_TRUE(reader.IsEnded());
}

// US-FW-021 CA-12 : le corps s'arrête à la taille annoncée ; un octet de plus, dans le même morceau ou dans le suivant, n'est
// jamais rendu.
TEST_F(HttpResponseReaderTest, GivesNoByteBeyondTheAnnouncedLength)
{
    const std::string body = ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nRIFFW");
    const std::string after = ReceiveAtOnce(reader, "AVE");

    EXPECT_EQ(body, "RIFF");
    EXPECT_EQ(after, "");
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

// US-FW-021 CA-12 : la connexion livre la réponse en morceaux de taille quelconque, coupés n'importe où (dans une ligne, entre
// `\r` et `\n`, entre l'en-tête et le corps) : le statut et le corps sont les mêmes.
TEST_P(PieceSizeTest, GivesTheSameStatusAndBodyWhateverTheSizeOfThePieces)
{
    const std::string body = ReceiveInPieces(reader, JingleResponse, GetParam());

    EXPECT_EQ(reader.Status(), std::optional<int>(200));
    EXPECT_EQ(body, JingleBody);
    EXPECT_TRUE(reader.IsEnded());
}

INSTANTIATE_TEST_SUITE_P(FromOneByteToTheWholeResponse, PieceSizeTest, ::testing::Values(1u, 2u, 3u, 7u, 64u, 1000u));

// US-FW-021 CA-8 et CA-12 : une connexion fermée avant la fin de l'en-tête (aucun octet, ligne de statut coupée, en-têtes sans
// ligne vide) n'a pas de réponse : statut négatif, comme un serveur injoignable, donc le silence sans relance.
TEST_P(ConnectionClosedInTheHeadTest, HasANegativeStatusWhenTheConnectionClosesBeforeTheEndOfTheHead)
{
    ReceiveAtOnce(reader, GetParam());

    reader.OnConnectionClosed();

    ASSERT_TRUE(reader.Status().has_value());
    EXPECT_LT(*reader.Status(), 0);
    EXPECT_FALSE(reader.IsEnded());
}

INSTANTIATE_TEST_SUITE_P(NothingCutStatusLineOrHeaders, ConnectionClosedInTheHeadTest,
                         ::testing::Values("", "HTTP/1.1 2", "HTTP/1.1 200 OK\r\n", "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n"));

// US-FW-021 CA-8 et CA-12 (constat reporté d'office) : un corps en `Transfer-Encoding` (`chunked`) n'est pas lu : statut
// négatif, aucun octet rendu, donc le silence. Le hub envoie ses fichiers avec `Content-Length`.
TEST_P(TransferEncodingTest, GivesANegativeStatusAndNoBody)
{
    const std::string body = ReceiveAtOnce(reader, "HTTP/1.1 200 OK\r\n" + GetParam() + "\r\n\r\n4\r\nRIFF\r\n0\r\n\r\n");

    EXPECT_EQ(reader.Status(), std::optional<int>(HttpResponseReader::failedStatus));
    EXPECT_EQ(body, "");
    EXPECT_FALSE(reader.IsEnded());
}

INSTANTIATE_TEST_SUITE_P(Chunked, TransferEncodingTest, ::testing::Values("Transfer-Encoding: chunked", "transfer-encoding: chunked"));

// US-FW-021 CA-8 et CA-12 : un en-tête illisible (ligne de statut hors HTTP/1.x ou sans code de trois chiffres, en-tête sans
// `:`, `Content-Length` qui n'est pas un nombre de neuf chiffres au plus) donne un statut négatif, sans attendre la fermeture,
// et aucun octet de corps.
TEST_P(UnreadableHeadTest, GivesANegativeStatusAndNoBody)
{
    const std::string body = ReceiveAtOnce(reader, GetParam() + "\r\n\r\nRIFF");

    EXPECT_EQ(reader.Status(), std::optional<int>(HttpResponseReader::failedStatus));
    EXPECT_EQ(body, "");
}

INSTANTIATE_TEST_SUITE_P(StatusLineHeaderOrLength, UnreadableHeadTest,
                         ::testing::Values("", "FOO 200 OK", "HTTP/2 200 OK", "HTTP/1.1", "HTTP/1.1 OK", "HTTP/1.1 20 OK", "HTTP/1.1 2x0 OK",
                                           "HTTP/1.1 2000 OK", "HTTP/1.1  200 OK", "HTTP/1.1-200 OK", "HTTP/1.1 200 OK\r\nNoColon",
                                           "HTTP/1.1 200 OK\r\nContent-Length: abc", "HTTP/1.1 200 OK\r\nContent-Length:",
                                           "HTTP/1.1 200 OK\r\nContent-Length: -4", "HTTP/1.1 200 OK\r\nContent-Length: 4x",
                                           "HTTP/1.1 200 OK\r\nContent-Length: 4 4", "HTTP/1.1 200 OK\r\nContent-Length: 1000000000"));

// US-FW-021 CA-12 : de l'autre côté de la borne, un en-tête lisible : HTTP/1.0, ligne de statut sans raison, `Content-Length`
// entouré d'espaces ou de tabulations, ou de neuf chiffres ; le statut est rendu et le corps attendu.
TEST_P(ReadableHeadTest, GivesTheStatusAndWaitsForTheBody)
{
    const std::string body = ReceiveAtOnce(reader, GetParam() + "\r\n\r\nRIFF");

    EXPECT_EQ(reader.Status(), std::optional<int>(200));
    EXPECT_EQ(body, "RIFF");
    EXPECT_FALSE(reader.IsEnded());
}

INSTANTIATE_TEST_SUITE_P(StatusLineAndLength, ReadableHeadTest,
                         ::testing::Values("HTTP/1.0 200 OK\r\nContent-Length: 5", "HTTP/1.1 200\r\nContent-Length: 5",
                                           "HTTP/1.1 200 OK\r\nContent-Length: \t 5 \t", "HTTP/1.1 200 OK\r\nContent-Length:5",
                                           "HTTP/1.1 200 OK\r\nContent-Length: 999999999"));

// US-FW-021 CA-8 et CA-12 : une ligne de statut ou d'en-tête de plus de 1 024 octets (CR final non compté) rend la réponse illisible :
// statut négatif, aucun octet de corps, donc le silence ; que la réponse arrive d'un coup ou par morceaux.
TEST_P(LongLineTest, MakesTheResponseUnreadableBeyondTheMaximumLineLength)
{
    const auto [statusLine, withCarriageReturn, pieceSize] = GetParam();

    const std::string body = Receive(ResponseWithALineOf(statusLine, MaxLineBytes + 1, withCarriageReturn));

    EXPECT_EQ(reader.Status(), std::optional<int>(HttpResponseReader::failedStatus));
    EXPECT_EQ(body, "");
    EXPECT_FALSE(reader.IsEnded());
}

// US-FW-021 CA-12 : de l'autre côté de la borne, une ligne de exactement 1 024 octets (CR final non compté) reste lisible.
TEST_P(LongLineTest, ReadsALineOfTheMaximumLength)
{
    const auto [statusLine, withCarriageReturn, pieceSize] = GetParam();

    const std::string body = Receive(ResponseWithALineOf(statusLine, MaxLineBytes, withCarriageReturn));

    EXPECT_EQ(reader.Status(), std::optional<int>(200));
    EXPECT_EQ(body, "RIFF");
}

// US-FW-021 CA-12 : une fois la réponse illisible, de longues entrées de plus ne la rendent pas lisible et ne rendent aucun octet de
// corps, même si elles contiennent une ligne vide et un `Content-Length` (que `line` ne grossisse plus n'est pas observable : privé).
TEST_P(LongLineTest, StaysUnreadableWhateverComesAfterwards)
{
    const auto [statusLine, withCarriageReturn, pieceSize] = GetParam();
    Receive(ResponseWithALineOf(statusLine, MaxLineBytes + 1, withCarriageReturn));

    const std::string body = Receive(std::string(100000, 'b') + "\r\n\r\nHTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nRIFF");

    EXPECT_EQ(reader.Status(), std::optional<int>(HttpResponseReader::failedStatus));
    EXPECT_EQ(body, "");
}

// US-FW-021 CA-12 : un seul CR suit une ligne pleine (1 024 octets) ; un flux de CR ne la fait pas grossir sans fin : une ligne de
// 1 024 octets suivie de plusieurs CR, ou de `\r\r\n`, est illisible. Né vert : mutant « le CR est accepté à toute longueur une fois
// la ligne pleine ».
TEST_P(LongLineTest, MakesTheResponseUnreadableWhenAFullLineIsFollowedByMoreThanOneCarriageReturn)
{
    const auto [statusLine, withCarriageReturn, pieceSize] = GetParam();
    const std::string lineEnd = withCarriageReturn ? "\r\r\n" : "\r\r\r\r\r\n";

    const std::string body = Receive(ResponseWithALineEndedBy(statusLine, MaxLineBytes, lineEnd));

    EXPECT_EQ(reader.Status(), std::optional<int>(HttpResponseReader::failedStatus));
    EXPECT_EQ(body, "");
}

INSTANTIATE_TEST_SUITE_P(StatusAndHeaderWithOrWithoutCarriageReturn, LongLineTest,
                         ::testing::Combine(::testing::Values(StatusLine, HeaderLine), ::testing::Bool(),
                                            ::testing::Values(size_t{0}, size_t{1}, size_t{7}, size_t{1000}, size_t{1025})));

// US-FW-021 CA-12, US-FW-025 CA-3 : le GET de l'`url` absolue telle que reçue, avec le jeton courant ; `Connection: close` demande au hub de
// fermer la connexion à la fin du corps.
TEST(HttpGetRequestTest, AsksForThePathOfTheUrlFromItsHostWithTheAuthorization)
{
    const std::optional<HttpGetRequest::Request> request =
        HttpGetRequest::For("https://192.168.1.183:3000/uploads/sounds/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f70.wav", "Bearer eyJ.current.token");

    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->host, "192.168.1.183");
    EXPECT_EQ(request->port, 3000);
    EXPECT_EQ(request->text, "GET /uploads/sounds/0193b1f4-7c2e-7d1a-9f00-2b3c4d5e6f70.wav HTTP/1.1\r\n"
                             "Host: 192.168.1.183:3000\r\n"
                             "Authorization: Bearer eyJ.current.token\r\n"
                             "Connection: close\r\n"
                             "\r\n");
}

// US-FW-021 CA-12 : sans port dans l'`url`, le port HTTPS par défaut, 443 ; l'en-tête `Host` reste l'hôte tel qu'écrit.
TEST(HttpGetRequestTest, ConnectsToPort443WhenTheUrlHasNoPort)
{
    const std::optional<HttpGetRequest::Request> request = HttpGetRequest::For("https://hub.local/uploads/sounds/a.wav", "Bearer t");

    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->host, "hub.local");
    EXPECT_EQ(request->port, 443);
    EXPECT_EQ(request->text, "GET /uploads/sounds/a.wav HTTP/1.1\r\nHost: hub.local\r\nAuthorization: Bearer t\r\nConnection: close\r\n\r\n");
}

// US-FW-021 CA-12 : une `url` sans chemin demande la racine.
TEST(HttpGetRequestTest, AsksForTheRootWhenTheUrlHasNoPath)
{
    const std::optional<HttpGetRequest::Request> request = HttpGetRequest::For("https://hub.local:3000", "Bearer t");

    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->port, 3000);
    EXPECT_EQ(request->text, "GET / HTTP/1.1\r\nHost: hub.local:3000\r\nAuthorization: Bearer t\r\nConnection: close\r\n\r\n");
}

// US-FW-021 CA-8 et CA-12 (constat reporté d'office), US-FW-025 CA-3 : une `url` autre que `https://hôte[:port][/chemin]` (http, autre schéma,
// schéma en majuscules, hôte vide, port vide, non numérique ou hors de 1 à 65535) n'a pas de GET : le téléchargement échoue,
// donc le silence. Le jeton ne part jamais en clair.
TEST_P(RefusedUrlTest, HasNoRequest)
{
    EXPECT_EQ(HttpGetRequest::For(GetParam(), "Bearer t"), std::nullopt);
}

INSTANTIATE_TEST_SUITE_P(SchemeHostOrPort, RefusedUrlTest,
                         ::testing::Values("http://hub.local/a.wav", "ftp://hub.local/a.wav", "HTTPS://hub.local/a.wav", "hub.local/a.wav", "",
                                           "https://", "https:///a.wav", "https://:3000/a.wav", "https://hub.local:/a.wav",
                                           "https://hub.local:30x0/a.wav", "https://hub.local:0/a.wav", "https://hub.local:65536/a.wav",
                                           "https://hub.local:-80/a.wav"));

// US-FW-021 CA-12 : de l'autre côté de la borne, les ports 1 et 65535 sont pris tels quels.
TEST_P(PortBoundTest, IsTakenAsWritten)
{
    const std::optional<HttpGetRequest::Request> request = HttpGetRequest::For("https://hub.local:" + std::to_string(GetParam()) + "/a.wav", "Bearer t");

    ASSERT_TRUE(request.has_value());
    EXPECT_EQ(request->port, GetParam());
}

INSTANTIATE_TEST_SUITE_P(LowestAndHighest, PortBoundTest, ::testing::Values(1, 65535));

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
