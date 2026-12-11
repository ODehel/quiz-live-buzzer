#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <ostream>
#include <string>
#include <vector>
#include "WavHeaderReader.h"

namespace
{
using Bytes = std::vector<uint8_t>;

void AppendText(Bytes &bytes, const char *fourCharacters)
{
    for (int i = 0; i < 4; ++i)
        bytes.push_back(static_cast<uint8_t>(fourCharacters[i]));
}

void AppendLittleEndian(Bytes &bytes, uint32_t value, int size)
{
    for (int i = 0; i < size; ++i)
        bytes.push_back(static_cast<uint8_t>(value >> (8 * i)));
}

// Un bloc RIFF : identifiant, taille du corps, corps, puis l'octet de bourrage si la taille est impaire.
Bytes Chunk(const char *id, const Bytes &body)
{
    Bytes chunk;
    AppendText(chunk, id);
    AppendLittleEndian(chunk, static_cast<uint32_t>(body.size()), 4);
    chunk.insert(chunk.end(), body.begin(), body.end());
    if (body.size() % 2 == 1)
        chunk.push_back(0);
    return chunk;
}

// Le corps d'un bloc `fmt ` de 16 octets : code de format, canaux, fréquence, débit, alignement, bits.
Bytes FormatBody(uint16_t formatCode, uint16_t channels, uint32_t sampleRate, uint16_t bitsPerSample)
{
    Bytes body;
    AppendLittleEndian(body, formatCode, 2);
    AppendLittleEndian(body, channels, 2);
    AppendLittleEndian(body, sampleRate, 4);
    AppendLittleEndian(body, sampleRate * channels * bitsPerSample / 8, 4);
    AppendLittleEndian(body, channels * bitsPerSample / 8, 2);
    AppendLittleEndian(body, bitsPerSample, 2);
    return body;
}

// Un fichier `RIFF` … `WAVE` fait des blocs donnés, dans l'ordre.
Bytes Wav(std::initializer_list<Bytes> chunks)
{
    Bytes content;
    AppendText(content, "WAVE");
    for (const Bytes &chunk : chunks)
        content.insert(content.end(), chunk.begin(), chunk.end());
    Bytes file;
    AppendText(file, "RIFF");
    AppendLittleEndian(file, static_cast<uint32_t>(content.size()), 4);
    file.insert(file.end(), content.begin(), content.end());
    return file;
}

const Bytes someAudio = {0x01, 0x02, 0x03, 0x04};
}

// US-FW-021 CA-12 : un WAV PCM 16 bits mono est accepté, à la fréquence lue dans l'en-tête.
TEST(WavHeaderReaderTest, AcceptsAMonoPcm16BitsFileAtTheSampleRateOfItsHeader)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", someAudio)});
    WavHeaderReader reader;

    reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.SampleRate(), 16000u);
    EXPECT_EQ(reader.Channels(), 1u);
}

// Hors de l'espace de noms anonyme : googletest en fait un membre de ses fabriques de tests (-Werror=subobject-linkage en CI).
struct AcceptedFormat
{
    uint16_t channels;
    uint32_t sampleRate;
};

void PrintTo(const AcceptedFormat &format, std::ostream *os)
{
    *os << format.channels << " channel(s) at " << format.sampleRate << " Hz";
}

class AcceptedFormatTest : public ::testing::TestWithParam<AcceptedFormat>
{
};

// US-FW-021 CA-12 : PCM 16 bits, mono ou stéréo, de 8 000 à 48 000 Hz inclus ; les canaux et la fréquence sont ceux de l'en-tête.
TEST_P(AcceptedFormatTest, IsAcceptedWithTheChannelsAndTheSampleRateOfItsHeader)
{
    const AcceptedFormat format = GetParam();
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, format.channels, format.sampleRate, 16)), Chunk("data", someAudio)});
    WavHeaderReader reader;

    reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.Channels(), format.channels);
    EXPECT_EQ(reader.SampleRate(), format.sampleRate);
}

INSTANTIATE_TEST_SUITE_P(WavHeaderReaderTest, AcceptedFormatTest,
                         ::testing::Values(AcceptedFormat{1, 8000}, AcceptedFormat{2, 8000}, AcceptedFormat{1, 48000},
                                           AcceptedFormat{2, 48000}, AcceptedFormat{2, 44100}, AcceptedFormat{1, 22050}));

// US-FW-021 CA-12 : le flux arrive par morceaux ; tant que l'en-tête n'est pas complet, le lecteur demande d'autres octets.
TEST(WavHeaderReaderTest, NeedsMoreBytesUntilTheLastByteOfTheHeaderWhenFedOneByteAtATime)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 2, 44100, 16)), Chunk("data", someAudio)});
    const size_t headerSize = file.size() - someAudio.size();
    WavHeaderReader reader;

    for (size_t i = 0; i + 1 < headerSize; ++i)
    {
        reader.Feed(&file[i], 1);
        ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::NeedsMoreBytes) << "after byte " << i;
    }
    reader.Feed(&file[headerSize - 1], 1);

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.Channels(), 2u);
    EXPECT_EQ(reader.SampleRate(), 44100u);
}

// US-FW-021 CA-12 : le morceau qui complète l'en-tête porte déjà de l'audio ; le lecteur dit combien de ses octets sont de l'en-tête.
TEST(WavHeaderReaderTest, TellsHowManyBytesOfThePieceBelongToTheHeader)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", someAudio)});
    WavHeaderReader reader;
    reader.Feed(file.data(), 10);

    const size_t headerBytes = reader.Feed(&file[10], file.size() - 10);

    EXPECT_EQ(headerBytes, file.size() - 10 - someAudio.size());
}

// Hors de l'espace de noms anonyme, comme `AcceptedFormat`.
struct RefusedFile
{
    const char *name;
    std::vector<uint8_t> file;
};

class RefusedFileTest : public ::testing::TestWithParam<RefusedFile>
{
};

void PrintTo(const RefusedFile &refused, std::ostream *os)
{
    *os << refused.name;
}

namespace
{
std::string NameOf(const ::testing::TestParamInfo<RefusedFile> &info)
{
    return info.param.name;
}

Bytes Overwritten(Bytes file, size_t offset, const char *fourCharacters)
{
    for (int i = 0; i < 4; ++i)
        file[offset + i] = static_cast<uint8_t>(fourCharacters[i]);
    return file;
}

Bytes WithFormat(const Bytes &formatBody)
{
    return Wav({Chunk("fmt ", formatBody), Chunk("data", someAudio)});
}

// `WAVE_FORMAT_EXTENSIBLE` (0xFFFE) portant du PCM 16 bits mono : bloc `fmt ` de 40 octets, sous-format PCM.
Bytes ExtensiblePcm16BitsMono()
{
    Bytes body = FormatBody(0xFFFE, 1, 16000, 16);
    AppendLittleEndian(body, 22, 2);     // taille de l'extension
    AppendLittleEndian(body, 16, 2);     // bits utiles
    AppendLittleEndian(body, 0x4, 4);    // canal central
    AppendLittleEndian(body, 0x0001, 4); // sous-format : KSDATAFORMAT_SUBTYPE_PCM
    for (uint8_t byte : {0x00, 0x00, 0x10, 0x00, 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71})
        body.push_back(byte);
    return body;
}

Bytes Truncated(Bytes bytes, size_t size)
{
    bytes.resize(size);
    return bytes;
}

const Bytes aGoodFile = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", someAudio)});
}

// US-FW-021 CA-12 : tout autre fichier est refusé (silence, CA-8), dont deux blocs `fmt ` et un bloc `data` vide (décision #160) ; le `Content-Type` ne compte pas, seuls les octets jugent (constat 14).
TEST_P(RefusedFileTest, IsRefused)
{
    const Bytes &file = GetParam().file;
    WavHeaderReader reader;

    reader.Feed(file.data(), file.size());

    EXPECT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Refused);
}

INSTANTIATE_TEST_SUITE_P(WavHeaderReaderTest, RefusedFileTest,
                         ::testing::Values(RefusedFile{"NotRiff", Overwritten(aGoodFile, 0, "RIFX")},
                                           RefusedFile{"NotWave", Overwritten(aGoodFile, 8, "AVI ")},
                                           RefusedFile{"Adpcm", WithFormat(FormatBody(2, 1, 16000, 4))},
                                           RefusedFile{"Float", WithFormat(FormatBody(3, 1, 16000, 32))},
                                           RefusedFile{"ExtensibleEvenWithPcm16Bits", WithFormat(ExtensiblePcm16BitsMono())},
                                           RefusedFile{"Pcm8Bits", WithFormat(FormatBody(1, 1, 16000, 8))},
                                           RefusedFile{"Pcm24Bits", WithFormat(FormatBody(1, 1, 16000, 24))},
                                           RefusedFile{"NoChannel", WithFormat(FormatBody(1, 0, 16000, 16))},
                                           RefusedFile{"ThreeChannels", WithFormat(FormatBody(1, 3, 16000, 16))},
                                           RefusedFile{"Below8000Hz", WithFormat(FormatBody(1, 1, 7999, 16))},
                                           RefusedFile{"Above48000Hz", WithFormat(FormatBody(1, 1, 48001, 16))},
                                           RefusedFile{"FormatChunkWithoutBitsPerSample", WithFormat(Truncated(FormatBody(1, 1, 16000, 16), 14))},
                                           RefusedFile{"DataBeforeFormat", Wav({Chunk("data", someAudio), Chunk("fmt ", FormatBody(1, 1, 16000, 16))})},
                                           RefusedFile{"FormatChunkOneByteShortOfItsBits", WithFormat(Truncated(FormatBody(1, 1, 16000, 16), 15))},
                                           RefusedFile{"TwoFormatChunks", Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("fmt ", FormatBody(1, 2, 44100, 16)),
                                                                                Chunk("data", someAudio)})},
                                           RefusedFile{"EmptyData", Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", {})})}),
                         NameOf);

namespace
{
const Bytes someMetadata = {'I', 'N', 'F', 'O', 'I', 'S', 'F', 'T', 0x02, 0x00, 0x00, 0x00, 'x', 0x00};
}

// US-FW-021 CA-12 : un bloc inconnu avant `fmt ` (ici `LIST`) est sauté ; le format et le début de l'audio sont ceux qui suivent.
TEST(WavHeaderReaderTest, SkipsAnUnknownChunkBeforeTheFormat)
{
    const Bytes file = Wav({Chunk("LIST", someMetadata), Chunk("fmt ", FormatBody(1, 2, 22050, 16)), Chunk("data", someAudio)});
    WavHeaderReader reader;

    const size_t headerBytes = reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.Channels(), 2u);
    EXPECT_EQ(reader.SampleRate(), 22050u);
    EXPECT_EQ(headerBytes, file.size() - someAudio.size());
}

namespace
{
const Bytes anOddSizedBody = {'a', 'b', 'c'};
}

// US-FW-021 CA-12 : un bloc de taille impaire est suivi d'un octet de bourrage (format RIFF), sauté avec lui.
TEST(WavHeaderReaderTest, SkipsThePaddingByteOfAnOddSizedChunk)
{
    const Bytes file = Wav({Chunk("LIST", anOddSizedBody), Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", someAudio)});
    WavHeaderReader reader;

    const size_t headerBytes = reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(headerBytes, file.size() - someAudio.size());
}

namespace
{
Bytes Extended(Bytes formatBody, const Bytes &extension)
{
    formatBody.insert(formatBody.end(), extension.begin(), extension.end());
    return formatBody;
}
}

// US-FW-021 CA-12 : un bloc `fmt ` PCM plus long que 16 octets est lu sur ses 16 premiers ; le reste, bourrage compris, est sauté.
TEST(WavHeaderReaderTest, SkipsTheRestOfAnOddSizedFormatChunkWithItsPadding)
{
    const Bytes file = Wav({Chunk("fmt ", Extended(FormatBody(1, 2, 32000, 16), {0x00})), Chunk("data", someAudio)});
    WavHeaderReader reader;

    const size_t headerBytes = reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.SampleRate(), 32000u);
    EXPECT_EQ(headerBytes, file.size() - someAudio.size());
}

// US-FW-021 CA-12 : un bloc inconnu entre `fmt ` et `data` (ici `fact`) est sauté aussi.
TEST(WavHeaderReaderTest, SkipsAnUnknownChunkBetweenTheFormatAndTheData)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 11025, 16)), Chunk("fact", {0x10, 0x00, 0x00, 0x00}), Chunk("data", someAudio)});
    WavHeaderReader reader;

    const size_t headerBytes = reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.SampleRate(), 11025u);
    EXPECT_EQ(headerBytes, file.size() - someAudio.size());
}

namespace
{
constexpr size_t aLargeChunkSize = 100000;
constexpr size_t aPieceSize = 1000;
}

// US-FW-021 CA-12 : un gros bloc inconnu arrive en plusieurs morceaux ; il est sauté au fil des morceaux, jamais gardé en mémoire.
TEST(WavHeaderReaderTest, SkipsALargeUnknownChunkAcrossPiecesWithoutKeepingIt)
{
    const Bytes file = Wav({Chunk("LIST", Bytes(aLargeChunkSize, 0x55)), Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", someAudio)});
    const size_t headerSize = file.size() - someAudio.size();
    WavHeaderReader reader;

    size_t headerBytes = 0;
    for (size_t offset = 0; offset < file.size() && reader.GetVerdict() == WavHeaderReader::Verdict::NeedsMoreBytes; offset += aPieceSize)
    {
        const size_t pieceSize = std::min(aPieceSize, file.size() - offset);
        headerBytes += reader.Feed(&file[offset], pieceSize);
    }

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(headerBytes, headerSize);
    EXPECT_LT(sizeof(WavHeaderReader), aPieceSize / 10);
}

// US-FW-021 CA-12 (décision #160) : la taille de `data` est rendue ; un bloc placé après `data` (ici `LIST`) n'est pas de l'audio.
TEST(WavHeaderReaderTest, TellsTheSizeOfTheDataSoThatAChunkAfterItIsNotAudio)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", someAudio), Chunk("LIST", someMetadata)});
    WavHeaderReader reader;

    reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.DataSize(), someAudio.size());
}

namespace
{
constexpr uint32_t aDataSizeUsingItsFourBytes = 0x01020304;
}

// US-FW-021 CA-12 (décision #160) : la taille de `data` est lue dans l'en-tête de son bloc, avant que l'audio n'arrive.
TEST(WavHeaderReaderTest, ReadsTheSizeOfTheDataInTheHeaderOfItsChunkBeforeTheAudio)
{
    Bytes header = Wav({Chunk("fmt ", FormatBody(1, 2, 44100, 16))});
    AppendText(header, "data");
    AppendLittleEndian(header, aDataSizeUsingItsFourBytes, 4);
    WavHeaderReader reader;

    reader.Feed(header.data(), header.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.DataSize(), aDataSizeUsingItsFourBytes);
}

// US-FW-021 CA-12 (décision #160) : la taille rendue est celle qu'annonce `data`, sans l'octet de bourrage d'une taille impaire.
TEST(WavHeaderReaderTest, TellsTheSizeOfAnOddSizedDataWithoutItsPaddingByte)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", anOddSizedBody)});
    WavHeaderReader reader;

    reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.DataSize(), anOddSizedBody.size());
}

namespace
{
const Bytes oneMonoSample = {0x34, 0x12};
}

// US-FW-021 CA-12 (décision #160) : de l'autre côté de la borne du bloc `data` vide, un seul échantillon mono est accepté.
TEST(WavHeaderReaderTest, AcceptsADataChunkOfASingleMonoSample)
{
    const Bytes file = Wav({Chunk("fmt ", FormatBody(1, 1, 16000, 16)), Chunk("data", oneMonoSample)});
    WavHeaderReader reader;

    reader.Feed(file.data(), file.size());

    ASSERT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
    EXPECT_EQ(reader.DataSize(), oneMonoSample.size());
}

// US-FW-021 CA-12 : une fois l'en-tête accepté, le lecteur ne lit plus rien ; les morceaux suivants sont de l'audio.
TEST(WavHeaderReaderTest, ReadsNothingMoreOnceAccepted)
{
    WavHeaderReader reader;
    reader.Feed(aGoodFile.data(), aGoodFile.size());

    const size_t firstHeaderBytes = reader.Feed(someAudio.data(), someAudio.size());
    const size_t secondHeaderBytes = reader.Feed(someAudio.data(), someAudio.size());

    EXPECT_EQ(firstHeaderBytes, 0u);
    EXPECT_EQ(secondHeaderBytes, 0u);
    EXPECT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Accepted);
}

// US-FW-021 CA-12 : une fois le fichier refusé, le lecteur ne lit plus rien, quoi qu'on lui donne ensuite.
TEST(WavHeaderReaderTest, ReadsNothingMoreOnceRefused)
{
    const Bytes refused = Overwritten(aGoodFile, 0, "RIFX");
    WavHeaderReader reader;
    reader.Feed(refused.data(), refused.size());

    const size_t firstHeaderBytes = reader.Feed(aGoodFile.data(), aGoodFile.size());
    const size_t secondHeaderBytes = reader.Feed(aGoodFile.data(), aGoodFile.size());

    EXPECT_EQ(firstHeaderBytes, 0u);
    EXPECT_EQ(secondHeaderBytes, 0u);
    EXPECT_EQ(reader.GetVerdict(), WavHeaderReader::Verdict::Refused);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
