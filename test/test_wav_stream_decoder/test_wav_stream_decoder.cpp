#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "../mocks/WavFiles.h"
#include "WavStreamDecoder.h"

namespace
{
using namespace wavfiles;
using Samples = std::vector<int16_t>;

// Un fichier WAV 16 bits à 16 kHz dont l'audio est la suite d'octets donnée.
Bytes FileOf(uint16_t channels, const Bytes &audio)
{
    return Wav({Chunk("fmt ", FormatBody(1, channels, 16000, 16)), Chunk("data", audio)});
}

Bytes LittleEndianSamples(const Samples &samples)
{
    Bytes audio;
    for (int16_t sample : samples)
        AppendLittleEndian(audio, static_cast<uint16_t>(sample), 2);
    return audio;
}

// Nourrit le décodeur du fichier par morceaux de la taille donnée et rend les échantillons qu'il a produits.
Samples DecodedIn(WavStreamDecoder &decoder, const Bytes &file, size_t pieceSize)
{
    Samples samples;
    for (size_t offset = 0; offset < file.size(); offset += pieceSize)
        decoder.Feed(&file[offset], std::min(pieceSize, file.size() - offset), [&samples](int16_t sample) { samples.push_back(sample); });
    return samples;
}
}

// US-FW-021 CA-12 : un WAV mono est rendu tel quel, un échantillon par échantillon du fichier.
TEST(WavStreamDecoderTest, PassesAMonoStreamThroughAsIs)
{
    const Bytes file = FileOf(1, LittleEndianSamples({1, -2, 300, -32768, 32767}));
    WavStreamDecoder decoder;

    const Samples samples = DecodedIn(decoder, file, file.size());

    EXPECT_EQ(samples, (Samples{1, -2, 300, -32768, 32767}));
}

// US-FW-021 CA-12 : la stéréo est mixée en mono, un échantillon pour chaque paire gauche et droite.
TEST(WavStreamDecoderTest, MixesAStereoStreamToMono)
{
    const Bytes file = FileOf(2, LittleEndianSamples({100, 300, -50, -150, 10, -10}));
    WavStreamDecoder decoder;

    const Samples samples = DecodedIn(decoder, file, file.size());

    EXPECT_EQ(samples, (Samples{200, -100, 0}));
}

// US-FW-021 CA-12 : le mixage ne déborde pas des 16 bits aux valeurs extrêmes (32 767 + 32 767, -32 768 + -32 768).
TEST(WavStreamDecoderTest, MixesTheExtremeValuesOfAStereoStreamWithoutOverflowing)
{
    const Bytes file = FileOf(2, LittleEndianSamples({32767, 32767, -32768, -32768, 32767, -32767}));
    WavStreamDecoder decoder;

    const Samples samples = DecodedIn(decoder, file, file.size());

    EXPECT_EQ(samples, (Samples{32767, -32768, 0}));
}

// US-FW-021 CA-8 et CA-12 : un fichier que l'en-tête refuse est dit refusé et ne donne aucun échantillon (silence).
TEST(WavStreamDecoderTest, ReportsAFileRefusedByTheHeaderAndPlaysNothing)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 7999, 16)), Chunk("data", LittleEndianSamples({1, 2, 3}))});
    WavStreamDecoder decoder;

    const Samples samples = DecodedIn(decoder, file, file.size());

    EXPECT_EQ(decoder.GetVerdict(), WavStreamDecoder::Verdict::Refused);
    EXPECT_TRUE(samples.empty());
}

// Un nombre d'octets par morceau : de l'octet isolé à plus que le fichier (le type est hors de l'espace de noms anonyme, -Werror=subobject-linkage).
class PieceSizeTest : public ::testing::TestWithParam<size_t>
{
};

// US-FW-021 CA-12 : une trame coupée entre deux morceaux est recollée, à toute position de coupe, en mono comme en stéréo.
TEST_P(PieceSizeTest, GivesTheSameSamplesWhateverTheSizeOfThePieces)
{
    const Samples left = {1000, -2000, 3000, -4000, 5000, -32768, 32767, 0, 7};
    Samples interleaved;
    for (int16_t sample : left)
    {
        interleaved.push_back(sample);
        interleaved.push_back(sample);
    }
    const Bytes monoFile = FileOf(1, LittleEndianSamples(left));
    const Bytes stereoFile = FileOf(2, LittleEndianSamples(interleaved));
    WavStreamDecoder monoDecoder;
    WavStreamDecoder stereoDecoder;

    const Samples mono = DecodedIn(monoDecoder, monoFile, GetParam());
    const Samples stereo = DecodedIn(stereoDecoder, stereoFile, GetParam());

    EXPECT_EQ(mono, left);
    EXPECT_EQ(stereo, left);
}

INSTANTIATE_TEST_SUITE_P(WavStreamDecoderTest, PieceSizeTest, ::testing::Values(1, 2, 3, 4, 5, 7, 11, 13, 1000));

// US-FW-021 CA-12 (décision #160) : seuls les octets annoncés par `data` sont lus ; ce qui suit dans le flux est ignoré.
TEST(WavStreamDecoderTest, StopsAtTheSizeOfTheDataAndIgnoresTheBytesAfterIt)
{
    Bytes file = FileOf(1, LittleEndianSamples({10, -20, 30}));
    const Bytes extra = {0x55, 0x66, 0x77, 0x88, 0x99};
    file.insert(file.end(), extra.begin(), extra.end());
    WavStreamDecoder decoder;

    const Samples samples = DecodedIn(decoder, file, file.size());

    EXPECT_EQ(samples, (Samples{10, -20, 30}));
}

// US-FW-021 CA-12 (décision #160) : un bloc `LIST` placé après `data` n'est jamais joué, quelle que soit la découpe du flux en morceaux.
TEST_P(PieceSizeTest, NeverPlaysAListChunkAfterTheData)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 2, 16000, 16)), Chunk("data", LittleEndianSamples({4, 6, -8, -12})),
                            Chunk("LIST", Bytes(100, 0x7F))});
    WavStreamDecoder decoder;

    const Samples samples = DecodedIn(decoder, file, GetParam());

    EXPECT_EQ(samples, (Samples{5, -10}));
}

// US-FW-021 CA-12 (décision #160, constat de #160) : un `data` dont la taille n'est pas un nombre de trames entières
// (3 octets en mono, 6 en stéréo, que leur octet de bourrage suit) ne rend que les trames entières : la trame incomplète est abandonnée.
TEST(WavStreamDecoderTest, AbandonsTheIncompleteFrameAtTheEndOfTheData)
{
    const Bytes oddMono = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", Bytes{0x01, 0x00, 0x02})});
    const Bytes oddStereo = Wav({Chunk("fmt ", FormatBody(1, 2, 16000, 16)), Chunk("data", Bytes{0x0A, 0x00, 0x14, 0x00, 0x03, 0x00})});
    WavStreamDecoder monoDecoder;
    WavStreamDecoder stereoDecoder;

    const Samples mono = DecodedIn(monoDecoder, oddMono, oddMono.size());
    const Samples stereo = DecodedIn(stereoDecoder, oddStereo, oddStereo.size());

    EXPECT_EQ(mono, (Samples{1}));
    EXPECT_EQ(stereo, (Samples{15}));
}

// US-FW-021 CA-12 : le décodeur dit que le flux est terminé dès que les octets annoncés par `data` sont lus, pas avant.
TEST(WavStreamDecoderTest, IsFinishedOnceTheAnnouncedBytesAreRead)
{
    const Bytes file = FileOf(1, LittleEndianSamples({1, 2, 3}));
    const size_t beforeTheLastByte = file.size() - 1;
    WavStreamDecoder decoder;

    DecodedIn(decoder, Bytes(file.begin(), file.begin() + beforeTheLastByte), beforeTheLastByte);
    const bool finishedBeforeTheLastByte = decoder.IsFinished();
    decoder.Feed(&file[beforeTheLastByte], 1, [](int16_t) {});

    EXPECT_FALSE(finishedBeforeTheLastByte);
    EXPECT_TRUE(decoder.IsFinished());
}

// US-FW-021 CA-12 : un flux dont l'en-tête n'est pas lu, ou refusé, n'est pas « terminé » : il n'a rien rendu.
TEST(WavStreamDecoderTest, IsNotFinishedWhileTheHeaderIsIncompleteOrRefused)
{
    const Bytes refused = Wav({Chunk("fmt ", FormatBody(1, 1, 7999, 16)), Chunk("data", LittleEndianSamples({1}))});
    WavStreamDecoder untouched;
    WavStreamDecoder halfHeader;
    WavStreamDecoder refusing;

    DecodedIn(halfHeader, Bytes(refused.begin(), refused.begin() + 20), 20);
    DecodedIn(refusing, refused, refused.size());

    EXPECT_FALSE(untouched.IsFinished());
    EXPECT_FALSE(halfHeader.IsFinished());
    EXPECT_FALSE(refusing.IsFinished());
}

// US-FW-021 CA-12 et CA-6 (constat reporté) : un flux arrêté avant la taille annoncée garde ce qui est arrivé et se termine ;
// la trame incomplète du bout est abandonnée, et rien de ce qui arrive après n'est rendu.
TEST(WavStreamDecoderTest, KeepsWhatArrivedWhenTheStreamStopsBeforeTheAnnouncedSize)
{
    const Bytes whole = FileOf(1, LittleEndianSamples({11, 22, 33, 44}));
    const size_t cutInTheThirdSample = whole.size() - 3;
    WavStreamDecoder decoder;
    Samples samples = DecodedIn(decoder, Bytes(whole.begin(), whole.begin() + cutInTheThirdSample), cutInTheThirdSample);

    decoder.Finish();
    const Samples afterTheEnd = DecodedIn(decoder, Bytes(whole.begin() + cutInTheThirdSample, whole.end()), 3);

    EXPECT_EQ(samples, (Samples{11, 22}));
    EXPECT_EQ(decoder.GetVerdict(), WavStreamDecoder::Verdict::Accepted);
    EXPECT_TRUE(decoder.IsFinished());
    EXPECT_TRUE(afterTheEnd.empty());
}

// US-FW-021 CA-8 et CA-12 : un flux qui s'arrête avant la fin de son en-tête n'est pas décodable : refusé, silence.
TEST(WavStreamDecoderTest, RefusesAStreamThatStopsInTheMiddleOfItsHeader)
{
    const Bytes file = FileOf(1, LittleEndianSamples({1, 2}));
    WavStreamDecoder decoder;
    const Samples samples = DecodedIn(decoder, Bytes(file.begin(), file.begin() + 30), 30);

    decoder.Finish();

    EXPECT_EQ(decoder.GetVerdict(), WavStreamDecoder::Verdict::Refused);
    EXPECT_TRUE(samples.empty());
}

// US-FW-021 CA-12 : le fichier coupé en deux morceaux à n'importe quelle position, en plein milieu de l'en-tête compris,
// donne les mêmes échantillons que le fichier d'un coup.
TEST(WavStreamDecoderTest, GivesTheSameSamplesWhereverTheStreamIsCutInTwo)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 2, 16000, 16)), Chunk("LIST", Bytes(5, 0x11)), Chunk("data", LittleEndianSamples({2, 4, -6, -8, 100, 300}))});
    for (size_t cut = 1; cut < file.size(); ++cut)
    {
        WavStreamDecoder decoder;
        Samples samples;
        const auto keep = [&samples](int16_t sample) { samples.push_back(sample); };

        decoder.Feed(&file[0], cut, keep);
        decoder.Feed(&file[cut], file.size() - cut, keep);

        ASSERT_EQ(samples, (Samples{3, -7, 200})) << "cut at byte " << cut;
    }
}

namespace
{
constexpr size_t aLargeDataSize = 200000;
constexpr size_t aPieceSize = 1000;
constexpr size_t aFewDozensOfBytes = 128;
}

// US-FW-021 CA-12 : un gros fichier passe par petits morceaux sans que le décodeur n'en garde rien : il ne pèse que quelques dizaines d'octets.
TEST(WavStreamDecoderTest, DecodesALargeFileInPiecesWithoutKeepingIt)
{
    const Bytes file = FileOf(2, Bytes(aLargeDataSize, 0x00));
    WavStreamDecoder decoder;

    const Samples samples = DecodedIn(decoder, file, aPieceSize);

    EXPECT_EQ(samples.size(), aLargeDataSize / 4);
    EXPECT_TRUE(decoder.IsFinished());
    EXPECT_LT(sizeof(WavStreamDecoder), aFewDozensOfBytes);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
