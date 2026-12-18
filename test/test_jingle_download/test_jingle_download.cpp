#include <gtest/gtest.h>

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "../mocks/JingleDownloaderFixture.h"
#include "../mocks/WavFiles.h"
#include "AcceptedTokenTracker.h"
#include "JingleDownloader.h"

namespace
{
using namespace jingledownload;
using namespace wavfiles;

class JingleDownloaderTest : public JingleDownloaderFixture
{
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

// US-FW-021 CA-12 et constat 11 : le jeton est lu au moment du GET ; un jeton renouvelé entre deux jingles sert au second.
TEST_F(JingleDownloaderTest, ReadsTheTokenAtTheTimeOfEachRequest)
{
    tokenReader.token = "eyJ.first.token";
    downloader.Start(JingleUrl);
    tokenReader.token = "eyJ.renewed.token";

    downloader.Start(JingleUrl);

    ASSERT_EQ(http.requests.size(), 2u);
    EXPECT_EQ(http.requests[1].authorization, "Bearer eyJ.renewed.token");
}

// US-FW-021 CA-12 et constat 20, décision #181 : sans jeton accepté par le hub (jeton courant vide), aucun GET ne part.
TEST_F(JingleDownloaderTest, SendsNoRequestWithoutAnAcceptedToken)
{
    tokenReader.token = "";

    downloader.Start(JingleUrl);

    EXPECT_TRUE(http.requests.empty());
}

// US-FW-021 CA-8 et CA-12, constat 20, décision #181 : sans jeton accepté, le jingle échoue aussitôt (silence ; la file passe
// au son suivant), sans attendre le délai.
TEST_F(JingleDownloaderTest, FailsAtOnceWithoutAnAcceptedToken)
{
    tokenReader.token = "";

    downloader.Start(JingleUrl);

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
}

// US-FW-021 CA-8, constat 20, décision #181 : après cet échec, un tour ne lit rien et ne rend rien, même si des octets attendent,
// ne ferme aucun flux (aucun n'a été ouvert) et laisse l'échec tel quel.
TEST_F(JingleDownloaderTest, TurnsAfterAFailureWithoutAnAcceptedTokenTouchNoStream)
{
    tokenReader.token = "";
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, 2}));

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 0);
    EXPECT_TRUE(http.readCapacities.empty());
    EXPECT_TRUE(output.samples.empty());
}

// US-FW-021 CA-6, constat 20, décision #181 : un arrêt demandé après cet échec ne ferme aucun flux (aucun n'a été ouvert).
TEST_F(JingleDownloaderTest, StopAfterAFailureWithoutAnAcceptedTokenLeavesTheStreamAlone)
{
    tokenReader.token = "";
    downloader.Start(JingleUrl);

    downloader.Stop();

    EXPECT_EQ(http.closes, 0);
    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
}

// US-FW-021 CA-12 : les octets d'une réponse `200` sont décodés et leurs échantillons rendus à la sortie.
TEST_F(JingleDownloaderTest, PlaysTheSamplesOfAnOkResponse)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, -2, 300}));

    downloader.Advance();

    EXPECT_EQ(output.samples, (Samples{1, -2, 300}));
}

// US-FW-021 CA-10 et CA-12 : tant que la réponse n'est pas arrivée, le téléchargement attend, sans échec ni lecture.
TEST_F(JingleDownloaderTest, WaitsForTheResponseWithoutFailing)
{
    downloader.Start(JingleUrl);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Playing);
    EXPECT_EQ(http.closes, 0);
}

// US-FW-021 CA-8 et CA-12 : tant que le statut de la réponse n'est pas connu, rien n'est lu ni rendu, même si des octets
// attendent déjà dans la connexion (ils pourraient être le corps d'un `401` ou d'un `404`).
TEST_F(JingleDownloaderTest, ReadsAndPlaysNothingWhileTheStatusIsUnknownEvenIfBytesAreThere)
{
    downloader.Start(JingleUrl);
    http.Receive(MonoFileOf({1, -2, 300}));

    downloader.Advance();

    EXPECT_TRUE(http.readCapacities.empty());
    EXPECT_TRUE(output.samples.empty());
    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Playing);
}

class RefusedResponseTest : public JingleDownloaderTest, public ::testing::WithParamInterface<int>
{
};

// US-FW-021 CA-8 et CA-12 : une réponse autre que `200` (`401`, `404`, `500`, serveur injoignable) est un échec : rien n'est
// joué, même un corps lisible, et le flux est fermé ; aucune relance.
TEST_P(RefusedResponseTest, FailsClosesTheStreamAndPlaysNothing)
{
    downloader.Start(JingleUrl);
    http.Answer(GetParam());
    http.Receive(MonoFileOf({1, -2, 300}));

    downloader.Advance();
    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 1);
    EXPECT_TRUE(output.samples.empty());
    EXPECT_EQ(http.requests.size(), 1u);
}

INSTANTIATE_TEST_SUITE_P(NotOk, RefusedResponseTest, ::testing::Values(401, 404, 500, 204, -1));

// US-FW-021 CA-8 et CA-12 : un fichier que le décodeur refuse (ici, une fréquence hors bornes) est un échec : rien n'est
// joué et le flux est fermé, sans attendre la fin de la réponse.
TEST_F(JingleDownloaderTest, FailsAndClosesTheStreamOnAFileTheDecoderRefuses)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Wav({Chunk("fmt ", FormatBody(1, 1, 7999, 16)), Chunk("data", LittleEndianSamples({1, 2, 3}))}));

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 1);
    EXPECT_TRUE(output.samples.empty());
}

// US-FW-021 CA-8 et CA-12, décision #184 : un fichier que le décodeur refuse ne donne aucune fréquence à la sortie, le
// haut-parleur garde la sienne.
TEST_F(JingleDownloaderTest, GivesNoSampleRateForAFileTheDecoderRefuses)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Wav({Chunk("fmt ", FormatBody(1, 1, 7999, 16)), Chunk("data", LittleEndianSamples({1, 2, 3}))}));

    downloader.Advance();

    ASSERT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_TRUE(output.sampleRates.empty());
}

class SampleRateTest : public JingleDownloaderTest, public ::testing::WithParamInterface<uint32_t>
{
};

// US-FW-021 CA-12 : le son est joué à la fréquence lue dans l'en-tête du WAV, de 8 à 48 kHz : la sortie la reçoit, une fois.
TEST_P(SampleRateTest, GivesTheOutputTheSampleRateReadInTheHeader)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Wav({Chunk("fmt ", FormatBody(1, 1, GetParam(), 16)), Chunk("data", LittleEndianSamples({1, 2, 3}))}));

    downloader.Advance();

    EXPECT_EQ(output.sampleRates, (std::vector<uint32_t>{GetParam()}));
}

INSTANTIATE_TEST_SUITE_P(FromEightToFortyEightKilohertz, SampleRateTest, ::testing::Values(8000u, 22050u, 48000u));

// US-FW-021 CA-12 : la fréquence est donnée à la sortie avant son premier échantillon, jamais après (il serait joué à une autre).
TEST_F(JingleDownloaderTest, GivesTheSampleRateBeforeTheFirstSample)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, 2, 3}));

    downloader.Advance();

    EXPECT_EQ(output.writesWithoutSampleRate, 0);
    EXPECT_EQ(output.samples, (Samples{1, 2, 3}));
}

// US-FW-021 CA-12 : le son se termine à la fin de `data`, sans attendre la fin de la réponse (un bloc `LIST` peut suivre) :
// le flux est fermé.
TEST_F(JingleDownloaderTest, EndsAndClosesTheStreamAtTheEndOfTheData)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", LittleEndianSamples({1, 2})), Chunk("LIST", Bytes(8, 0))}));

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
    EXPECT_EQ(http.closes, 1);
    EXPECT_EQ(output.samples, (Samples{1, 2}));
}

// US-FW-021 CA-12 et constat 18 : une réponse finie avant la taille annoncée par `data` termine le son ; ce qui est arrivé
// est joué, le flux est fermé.
TEST_F(JingleDownloaderTest, EndsAndKeepsWhatArrivedWhenTheResponseEndsBeforeTheAnnouncedData)
{
    const Bytes file = MonoFileOf({1, 2, 3});
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(file.begin(), file.end() - 2));
    http.End();

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
    EXPECT_EQ(http.closes, 1);
    EXPECT_EQ(output.samples, (Samples{1, 2}));
}

class ResponseEndingInTheHeaderTest : public JingleDownloaderTest, public ::testing::WithParamInterface<size_t>
{
};

// US-FW-021 CA-8 et constat 18 : une réponse `200` finie avant la fin de l'en-tête du WAV (vide, ou coupée dans l'en-tête)
// n'est pas décodable : échec, flux fermé.
TEST_P(ResponseEndingInTheHeaderTest, FailsAndClosesTheStream)
{
    const Bytes file = MonoFileOf({1, 2, 3});
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(file.begin(), file.begin() + static_cast<std::ptrdiff_t>(GetParam())));
    http.End();

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 1);
}

INSTANTIATE_TEST_SUITE_P(EmptyOrCutInTheHeader, ResponseEndingInTheHeaderTest, ::testing::Values(0u, 20u));

// US-FW-021 CA-8 et CA-12, décision #178 : aucun son 10 s après l'envoi du GET (ici, aucune réponse) : échec, flux fermé.
TEST_F(JingleDownloaderTest, FailsAndClosesTheStreamWhenNoSoundComesWithinTheTimeoutOfTheRequest)
{
    downloader.Start(JingleUrl);
    clock.Advance(TimeoutMilliseconds);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 1);
}

// US-FW-021 CA-8, décision #178 : le délai part de l'envoi du GET ; une milliseconde avant, le téléchargement attend encore.
TEST_F(JingleDownloaderTest, KeepsWaitingForTheSoundUntilTheTimeoutCountedFromTheRequest)
{
    clock.SetNow(3000);
    downloader.Start(JingleUrl);
    clock.Advance(TimeoutMilliseconds - 1);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Playing);
    EXPECT_EQ(http.closes, 0);
}

// US-FW-021 CA-8, décision #178 (choix a) : le délai part de l'ENVOI du GET, pas de son retour ; un client qui met du temps à
// envoyer la requête ne rallonge pas l'attente du premier son.
TEST_F(JingleDownloaderTest, CountsTheTimeoutFromTheSendingOfTheRequestEvenWhenTheRequestTakesTime)
{
    constexpr unsigned long sendingTime = 4000;
    http.whileSending = [this]() { clock.Advance(sendingTime); };
    downloader.Start(JingleUrl);
    clock.Advance(TimeoutMilliseconds - sendingTime);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 1);
}

// US-FW-021 CA-8, décision #178 : le délai s'arrête au premier échantillon, pas à la réponse `200` ni aux premiers octets :
// une réponse dont les octets arrivent sans donner d'échantillon (un long bloc `LIST` avant `data`) échoue à 10 s.
TEST_F(JingleDownloaderTest, FailsWhenBytesArriveButNoSampleWithinTheTimeout)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("LIST", Bytes(4000, 0)), Chunk("data", LittleEndianSamples({1, 2}))});
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(file.begin(), file.begin() + 1000));
    downloader.Advance();
    clock.Advance(TimeoutMilliseconds - 1);
    http.Receive(Bytes(file.begin() + 1000, file.begin() + 2000));
    downloader.Advance();
    clock.Advance(1);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 1);
    EXPECT_TRUE(output.samples.empty());
}

// US-FW-021 CA-8, décision #178 (arbitrage non choisi par Olivier, point à challenger) : le tour où les 10 s échoient lit
// d'abord ce qui attend ; un premier échantillon décodé à ce tour sauve le jingle, qui continue.
TEST_F(JingleDownloaderTest, KeepsPlayingWhenTheFirstSampleIsDecodedAtTheTurnTheTimeoutFallsDue)
{
    const Bytes file = MonoFileOf(Samples(100, 7));
    downloader.Start(JingleUrl);
    http.Answer(200);
    clock.Advance(TimeoutMilliseconds);
    http.Receive(Bytes(file.begin(), file.begin() + 60));

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Playing);
    EXPECT_EQ(http.closes, 0);
    EXPECT_EQ(output.samples, Samples(8, 7));
}

// US-FW-021 CA-8, décision #178 : une fois le premier échantillon rendu, le délai « sans premier son » ne coupe plus le son ;
// un jingle dont les octets continuent d'arriver dure plus de 10 s.
TEST_F(JingleDownloaderTest, KeepsPlayingBeyondTheTimeoutOnceTheSoundHasStarted)
{
    const Bytes file = MonoFileOf(Samples(100, 7));
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(file.begin(), file.begin() + 60));
    downloader.Advance();
    clock.Advance(TimeoutMilliseconds / 2);
    http.Receive(Bytes(file.begin() + 60, file.begin() + 100));
    downloader.Advance();
    clock.Advance(TimeoutMilliseconds / 2);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Playing);
    EXPECT_EQ(http.closes, 0);
}

// US-FW-021 CA-8, décision #178 : un son commencé dont le flux ne reçoit plus aucun octet pendant 10 s est abandonné : échec,
// flux fermé ; ce qui est arrivé a été joué.
TEST_F(JingleDownloaderTest, FailsAndClosesAStartedStreamThatReceivesNoByteWithinTheTimeout)
{
    const Bytes file = MonoFileOf(Samples(100, 7));
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(file.begin(), file.begin() + 60));
    downloader.Advance();
    clock.Advance(TimeoutMilliseconds);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
    EXPECT_EQ(http.closes, 1);
    EXPECT_EQ(output.samples, Samples(8, 7));
}

// US-FW-021 CA-8, décision #178 : le délai d'un son commencé court depuis le DERNIER octet reçu ; une milliseconde avant, le son
// continue.
TEST_F(JingleDownloaderTest, KeepsPlayingUntilTheTimeoutCountedFromTheLastByte)
{
    const Bytes file = MonoFileOf(Samples(100, 7));
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(file.begin(), file.begin() + 60));
    downloader.Advance();
    clock.Advance(TimeoutMilliseconds / 2);
    http.Receive(Bytes(file.begin() + 60, file.begin() + 100));
    downloader.Advance();
    clock.Advance(TimeoutMilliseconds - 1);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Playing);
    EXPECT_EQ(http.closes, 0);
}

struct ElapsedAcrossTheOverflow
{
    unsigned long elapsedMilliseconds;
    JingleDownloader::Status expected;
};

class TimeoutAcrossTheOverflowTest : public JingleDownloaderTest, public ::testing::WithParamInterface<ElapsedAcrossTheOverflow>
{
};

// Clock.h : le compteur de millisecondes déborde ; un GET envoyé 1 000 ms avant le débordement attend toujours 10 s, ni plus
// ni moins : encore en attente avant le débordement (500 ms) et juste avant la borne (9 999 ms), échec à 10 000 ms.
TEST_P(TimeoutAcrossTheOverflowTest, CountsTheTimeoutAcrossTheOverflowOfTheClock)
{
    clock.SetNow(ULONG_MAX - 1000);
    downloader.Start(JingleUrl);
    clock.Advance(GetParam().elapsedMilliseconds);

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(BeforeAndAfterTheOverflow, TimeoutAcrossTheOverflowTest,
                         ::testing::Values(ElapsedAcrossTheOverflow{500, JingleDownloader::Status::Playing},
                                           ElapsedAcrossTheOverflow{TimeoutMilliseconds - 1, JingleDownloader::Status::Playing},
                                           ElapsedAcrossTheOverflow{TimeoutMilliseconds, JingleDownloader::Status::Failed}));

// US-FW-021 CA-6 : un arrêt demandé (perte de liaison, coupure par la file) ferme le flux aussitôt et termine le son ; plus rien n'est rendu
// ensuite, même si des octets arrivent encore.
TEST_F(JingleDownloaderTest, StopClosesTheStreamAtOnceAndPlaysNothingAfterwards)
{
    const Bytes file = MonoFileOf(Samples(100, 7));
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Bytes(file.begin(), file.begin() + 60));
    downloader.Advance();

    downloader.Stop();
    http.Receive(Bytes(file.begin() + 60, file.end()));
    downloader.Advance();

    EXPECT_EQ(http.closes, 1);
    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
    EXPECT_EQ(output.samples, Samples(8, 7));
}

// US-FW-021 CA-8 : avant tout jingle, rien ne joue (un futur lecteur répond `IsPlaying` faux) : un tour ne fait aucune requête
// et ne rend aucun échantillon, même si des octets attendent.
TEST_F(JingleDownloaderTest, PlaysNothingBeforeAJingleIsStarted)
{
    http.Answer(200);
    http.Receive(MonoFileOf({1, 2}));

    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
    EXPECT_TRUE(output.samples.empty());
    EXPECT_TRUE(http.requests.empty());
}

// US-FW-021 CA-5 et CA-6 : un arrêt demandé sans son en cours (la file coupe aussi quand rien ne joue) ne touche à aucun flux.
TEST_F(JingleDownloaderTest, StopWithoutASoundInProgressLeavesTheStreamAlone)
{
    downloader.Stop();

    EXPECT_EQ(http.closes, 0);
}

// US-FW-021 CA-3 et CA-12 : le jingle suivant est décodé depuis son propre en-tête, après la fin du précédent.
TEST_F(JingleDownloaderTest, DecodesTheNextJingleFromItsOwnHeader)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, 2}));
    downloader.Advance();

    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Wav({Chunk("fmt ", FormatBody(1, 2, 22050, 16)), Chunk("data", LittleEndianSamples({100, 300}))}));
    downloader.Advance();

    EXPECT_EQ(output.samples, (Samples{1, 2, 200}));
    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
}

// US-FW-021 CA-3 et CA-12 : le jingle suivant est joué à sa propre fréquence, lue dans son propre en-tête.
TEST_F(JingleDownloaderTest, GivesTheOutputTheSampleRateOfTheNextJingle)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, 2}));
    downloader.Advance();

    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(Wav({Chunk("fmt ", FormatBody(1, 2, 22050, 16)), Chunk("data", LittleEndianSamples({100, 300}))}));
    downloader.Advance();

    EXPECT_EQ(output.sampleRates, (std::vector<uint32_t>{16000, 22050}));
}

// US-FW-021 CA-8, décision #178 : pour le jingle suivant, le délai repart « sans premier son », depuis son propre GET.
TEST_F(JingleDownloaderTest, WaitsForTheFirstSoundOfTheNextJingleFromItsOwnRequest)
{
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf({1, 2}));
    downloader.Advance();
    clock.Advance(2 * TimeoutMilliseconds);

    downloader.Start(JingleUrl);
    clock.Advance(TimeoutMilliseconds - 1);
    downloader.Advance();

    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Playing);
}

// US-FW-021 CA-10 : le flux n'est lu que pour ce que la sortie prend sans bloquer ; le reste attend le tour suivant, rien n'est
// perdu ni écrit en trop.
TEST_F(JingleDownloaderTest, ReadsNoMoreThanTheOutputTakesWithoutBlocking)
{
    const Samples jingle{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf(jingle));

    for (int turn = 0; turn < 30; ++turn)
    {
        output.room = 3;
        downloader.Advance();
    }

    EXPECT_EQ(output.overflows, 0);
    EXPECT_EQ(output.samples, jingle);
}

// US-FW-021 CA-10 : quand assez d'octets attendent, un tour remplit la sortie à hauteur de sa place libre, ni moins (le débit
// suit la sortie) ni plus (elle bloquerait).
TEST_F(JingleDownloaderTest, FillsTheFreeRoomOfTheOutputInOneTurnWhenEnoughBytesWait)
{
    constexpr size_t freeRoom = 100;
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf(Samples(1000, 7)));
    downloader.Advance();
    const size_t samplesBefore = output.samples.size();
    output.room = freeRoom;

    downloader.Advance();

    EXPECT_EQ(output.samples.size() - samplesBefore, freeRoom);
    EXPECT_EQ(output.overflows, 0);
}

// US-FW-021 CA-10 et CA-12 : un gros jingle arrivé d'un coup est lu en morceaux bornés, un seul par tour de `loop()`, sans que
// le téléchargeur garde le fichier : il pèse moins d'un Kio, tampon compris.
TEST_F(JingleDownloaderTest, ReadsALargeJingleInSmallPiecesOnePerTurnWithoutKeepingIt)
{
    constexpr size_t aSmallFixedSize = 1024;
    Samples jingle;
    for (int i = 0; i < 20000; ++i)
        jingle.push_back(static_cast<int16_t>(i));
    downloader.Start(JingleUrl);
    http.Answer(200);
    http.Receive(MonoFileOf(jingle));

    constexpr int enoughTurns = 10000;
    int turns = 0;
    while (downloader.GetStatus() == JingleDownloader::Status::Playing && turns < enoughTurns)
    {
        downloader.Advance();
        ++turns;
    }

    ASSERT_EQ(downloader.GetStatus(), JingleDownloader::Status::Ended);
    EXPECT_EQ(output.samples, jingle);
    EXPECT_EQ(http.readCapacities.size(), static_cast<size_t>(turns));
    EXPECT_LE(*std::max_element(http.readCapacities.begin(), http.readCapacities.end()), aSmallFixedSize);
    EXPECT_LT(sizeof(JingleDownloader), aSmallFixedSize);
}

// US-FW-021 CA-12 et constat 11 : branché sur le vrai suivi du jeton accepté, le GET part avec le jeton accepté par le hub, pas avec celui qui attend encore sa réponse.
TEST(JingleDownloaderWithTheAcceptedTokenTrackerTest, RequestsWithTheTokenTheHubAcceptedNotTheOneWaitingForItsReply)
{
    FakeHttpStream http;
    FakeClock clock;
    FakeSampleOutput output;
    AcceptedTokenTracker tracker;
    JingleDownloader downloader{http, clock, tracker, output, TimeoutMilliseconds};
    tracker.OnTokenSent("eyJ.accepted.token", TokenKind::Auth);
    tracker.OnAuthSuccess();
    tracker.OnTokenSent("eyJ.waiting.token", TokenKind::Refresh);

    downloader.Start(JingleUrl);

    ASSERT_EQ(http.requests.size(), 1u);
    EXPECT_EQ(http.requests[0].authorization, "Bearer eyJ.accepted.token");
}

// US-FW-021 CA-12 et constat 20, décision #181 : branché sur le vrai suivi, un jingle demandé avant le premier `auth_success`
// (un jeton envoyé, pas encore accepté) ne fait aucun GET et échoue.
TEST(JingleDownloaderWithTheAcceptedTokenTrackerTest, RequestsNothingBeforeTheHubAcceptsAToken)
{
    FakeHttpStream http;
    FakeClock clock;
    FakeSampleOutput output;
    AcceptedTokenTracker tracker;
    JingleDownloader downloader{http, clock, tracker, output, TimeoutMilliseconds};
    tracker.OnTokenSent("eyJ.waiting.token", TokenKind::Auth);

    downloader.Start(JingleUrl);

    EXPECT_TRUE(http.requests.empty());
    EXPECT_EQ(downloader.GetStatus(), JingleDownloader::Status::Failed);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
