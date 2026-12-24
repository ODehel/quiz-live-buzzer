#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>
#include "../mocks/JingleDownloadFakes.h"
#include "../mocks/SoundFileFakes.h"
#include "../mocks/WavFiles.h"
#include "SystemSoundReader.h"

namespace
{
using namespace wavfiles;

class SystemSoundReaderTest : public ::testing::Test
{
protected:
    FakeSoundFiles files;
    FakeSampleOutput output;
    SystemSoundReader reader{files, output};

    void Provide(const std::string &soundId, const Samples &samples)
    {
        files.Add(soundId + ".wav", MonoFileOf(samples));
    }
};
}

// US-FW-021 CA-11 : le son système `sound_id` est le fichier `<sound_id>.wav`, ouvert tel quel.
TEST_F(SystemSoundReaderTest, StartOpensTheFileNamedAfterTheSoundId)
{
    Provide("BUZZ_PRESSED", {1});

    reader.Start("BUZZ_PRESSED");

    ASSERT_EQ(files.opens.size(), 1u);
    EXPECT_EQ(files.opens[0], "BUZZ_PRESSED.wav");
}

// US-FW-021 CA-8 et CA-11 : fichier absent, le son ne démarre pas, rien n'est lu.
TEST_F(SystemSoundReaderTest, AnAbsentFileFailsTheSound)
{
    reader.Start("BUZZ_PRESSED");

    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Failed);
}

// US-FW-021 CA-2 et CA-11 : un nom hors catalogue n'ouvre jamais de fichier (aucun chemin ne s'écrit par le hub).
TEST_F(SystemSoundReaderTest, ANameOutsideTheCatalogueOpensNoFile)
{
    files.Add("../config.wav", MonoFileOf({1}));

    reader.Start("../config");

    EXPECT_TRUE(files.opens.empty());
    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Failed);
}

// US-FW-021 CA-11 : un son demandé est en cours jusqu'à sa lecture complète.
TEST_F(SystemSoundReaderTest, AStartedSoundIsPlaying)
{
    Provide("BUZZ_PRESSED", {1, 2});

    reader.Start("BUZZ_PRESSED");

    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Playing);
}

// US-FW-021 CA-11 et CA-12 : les échantillons du fichier vont à la sortie, la fréquence de l'en-tête d'abord.
TEST_F(SystemSoundReaderTest, ATurnGivesTheSamplesOfTheFileToTheOutputAtTheRateOfItsHeader)
{
    Provide("BUZZ_PRESSED", {1, -2, 300});
    reader.Start("BUZZ_PRESSED");

    reader.Advance();

    EXPECT_EQ(output.samples, (Samples{1, -2, 300}));
    EXPECT_EQ(output.sampleRates, (std::vector<uint32_t>{16000}));
    EXPECT_EQ(output.writesWithoutSampleRate, 0);
}

// US-FW-021 CA-11 : le son est joué une seule fois ; le fichier lu en entier, il est fini et fermé.
TEST_F(SystemSoundReaderTest, TheWholeFileReadEndsTheSoundAndClosesTheFile)
{
    Provide("BUZZ_PRESSED", {1, -2, 300});
    reader.Start("BUZZ_PRESSED");

    reader.Advance();
    reader.Advance();

    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Ended);
    EXPECT_EQ(files.closes, 1);
    EXPECT_EQ(output.samples.size(), 3u);
}

// US-FW-021 CA-10 : un tour ne lit qu'un morceau de 512 octets, jamais le fichier entier.
TEST_F(SystemSoundReaderTest, ATurnReadsOnePieceOfTheFileOnly)
{
    Provide("BUZZ_PRESSED", Samples(1000, 7));
    reader.Start("BUZZ_PRESSED");

    reader.Advance();

    EXPECT_EQ(files.readCapacities, (std::vector<size_t>{512}));
    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Playing);
}

// US-FW-021 CA-10 : jamais plus d'octets que la sortie ne prend d'échantillons sans bloquer.
TEST_F(SystemSoundReaderTest, ATurnReadsNoMoreThanTheOutputTakesWithoutBlocking)
{
    Provide("BUZZ_PRESSED", Samples(100, 7));
    output.room = 10;
    reader.Start("BUZZ_PRESSED");

    reader.Advance();

    EXPECT_EQ(files.readCapacities, (std::vector<size_t>{20}));
    EXPECT_EQ(output.overflows, 0);
}

// US-FW-021 CA-8 : un fichier que le décodeur refuse (ici : pas un WAV) fait échouer le son et ferme le fichier.
TEST_F(SystemSoundReaderTest, AFileTheDecoderRefusesFailsTheSoundAndClosesTheFile)
{
    files.Add("BUZZ_PRESSED.wav", Bytes(64, 0x41));
    reader.Start("BUZZ_PRESSED");

    reader.Advance();

    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Failed);
    EXPECT_EQ(files.closes, 1);
    EXPECT_TRUE(output.samples.empty());
}

// US-FW-021 CA-8 : un fichier coupé avant la fin de son en-tête est refusé, pas joué.
TEST_F(SystemSoundReaderTest, AFileEndingInItsHeaderFailsTheSound)
{
    files.Add("BUZZ_PRESSED.wav", Bytes{'R', 'I', 'F', 'F'});
    reader.Start("BUZZ_PRESSED");

    reader.Advance();

    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Failed);
}

// US-FW-021 CA-6 : arrêter le son ferme le fichier et le termine ; sans son en cours, rien ne se passe.
TEST_F(SystemSoundReaderTest, StopClosesTheFileOfTheSoundInProgress)
{
    Provide("BUZZ_PRESSED", Samples(1000, 7));
    reader.Start("BUZZ_PRESSED");

    reader.Stop();

    EXPECT_EQ(files.closes, 1);
    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Ended);
}

TEST_F(SystemSoundReaderTest, StopWithoutASoundInProgressClosesNothing)
{
    reader.Stop();

    EXPECT_EQ(files.closes, 0);
}

// Sans son en cours, un tour ne lit rien.
TEST_F(SystemSoundReaderTest, ATurnWithoutASoundReadsNothing)
{
    reader.Advance();

    EXPECT_TRUE(files.readCapacities.empty());
}

// US-FW-021 CA-12 : le son suivant repart d'un décodeur neuf (fréquence redonnée à la sortie).
TEST_F(SystemSoundReaderTest, TheNextSoundStartsFromAFreshDecoder)
{
    Provide("BUZZ_PRESSED", {1});
    Provide("WRONG_ANSWER", {2});
    reader.Start("BUZZ_PRESSED");
    reader.Advance();
    reader.Advance();

    reader.Start("WRONG_ANSWER");
    reader.Advance();

    EXPECT_EQ(output.samples, (Samples{1, 2}));
    EXPECT_EQ(output.sampleRates.size(), 2u);
}

// US-FW-021 CA-8, CA-10 : une lecture de flash qui ne rend rien alors que le fichier n'est pas fini fait échouer le son, au lieu de bloquer la file.
TEST_F(SystemSoundReaderTest, AReadThatGivesNothingBeforeTheEndOfTheFileFailsTheSound)
{
    Provide("BUZZ_PRESSED", Samples(1000, 7));
    reader.Start("BUZZ_PRESSED");
    files.failsReading = true;

    reader.Advance();

    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Failed);
    EXPECT_EQ(files.closes, 1);
}

// US-FW-021 CA-10 : une sortie pleine (rien à lire ce tour-ci) n'est pas un échec : le son attend le tour suivant.
TEST_F(SystemSoundReaderTest, AFullOutputKeepsTheSoundWaitingWithoutFailingIt)
{
    Provide("BUZZ_PRESSED", Samples(100, 7));
    output.room = 0;
    reader.Start("BUZZ_PRESSED");

    reader.Advance();

    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Playing);
}

// US-FW-021 CA-10 : un fichier plus long que la place de la sortie se lit en plusieurs tours, jusqu'au dernier échantillon.
TEST_F(SystemSoundReaderTest, AFileLongerThanTheOutputIsReadOverSeveralTurnsUpToItsEnd)
{
    Samples samples;
    for (int i = 1; i <= 30; i++)
        samples.push_back(static_cast<int16_t>(i));
    Provide("BUZZ_PRESSED", samples);
    reader.Start("BUZZ_PRESSED");
    for (int turn = 0; turn < 10 && reader.GetStatus() == SystemSoundReader::Status::Playing; turn++)
    {
        output.room = 10; // l'en-tête de 44 octets prend aussi sa part du premier tour
        reader.Advance();
    }

    EXPECT_EQ(output.samples, samples);
    EXPECT_EQ(reader.GetStatus(), SystemSoundReader::Status::Ended);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
