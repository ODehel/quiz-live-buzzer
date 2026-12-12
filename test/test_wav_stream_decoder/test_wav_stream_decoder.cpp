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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
