#ifndef SYSTEM_SOUND_READER_H
#define SYSTEM_SOUND_READER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include "SampleOutput.h"
#include "SoundFiles.h"
#include "SystemSounds.h"
#include "WavStreamDecoder.h"

// Lit un son système, le fichier `<sound_id>.wav` de la partition de données, et rend ses échantillons à la sortie, précédés de la
// fréquence lue dans l'en-tête (US-FW-021 CA-11, CA-12). Une seule lecture, sans boucle. Comme `JingleDownloader`, `Advance`
// avance d'un pas sans bloquer (CA-10) : un morceau de 512 octets au plus, jamais plus que la sortie ne prend. Fichier absent,
// refusé par le décodeur ou coupé dans son en-tête : `Failed`, sans relance (CA-8). Un nom hors catalogue n'ouvre aucun fichier
// (CA-2). Le fichier est fermé dans tous les cas où le son se termine, et à `Stop` (CA-6). Pas de délai : un fichier local ne se fige pas ; une lecture qui ne rend rien avant la fin du fichier fait échouer le son.
class SystemSoundReader
{
public:
    enum class Status
    {
        Playing,
        Ended,
        Failed
    };

private:
    static constexpr size_t bufferSize = 512;
    static constexpr const char *extension = ".wav";

    SoundFiles &files;
    SampleOutput &sampleOutput;
    WavStreamDecoder decoder;
    uint8_t buffer[bufferSize] = {};
    Status status = Status::Ended;
    bool soundStarted = false;

    void Close(Status outcome)
    {
        files.Close();
        status = outcome;
    }

    size_t ReadableBytes() const
    {
        const size_t freeSamples = sampleOutput.FreeSamples();
        return freeSamples < bufferSize / WavHeaderReader::bytesPerSample ? freeSamples * WavHeaderReader::bytesPerSample : bufferSize;
    }

public:
    SystemSoundReader(SoundFiles &files, SampleOutput &sampleOutput) : files(files), sampleOutput(sampleOutput)
    {
    }

    // Lance le son `soundId`, ou échoue aussitôt ; le précédent doit être fini ou arrêté.
    void Start(const std::string &soundId)
    {
        decoder = WavStreamDecoder{};
        soundStarted = false;
        status = SystemSounds::IsInCatalogue(soundId) && files.Open(soundId + extension) ? Status::Playing : Status::Failed;
    }

    // Un tour du son. Sans effet hors d'un son en cours.
    void Advance()
    {
        if (status != Status::Playing)
            return;
        const size_t wanted = ReadableBytes();
        const size_t received = files.Read(buffer, wanted);
        // Une lecture de flash qui ne rend rien alors que le fichier n'est pas fini : le son échoue, la file ne reste pas bloquée (CA-8).
        // Une sortie pleine (rien demandé) n'est pas un échec : le son attend le tour suivant.
        if (wanted > 0 && received == 0 && !files.IsEnded())
        {
            Close(Status::Failed);
            return;
        }
        decoder.Feed(buffer, received, [this](int16_t sample)
                     {
                         if (!soundStarted)
                             sampleOutput.SetSampleRate(decoder.SampleRate());
                         sampleOutput.Write(sample);
                         soundStarted = true;
                     });
        if (files.IsEnded())
            decoder.Finish();
        if (decoder.GetVerdict() == WavStreamDecoder::Verdict::Refused)
            Close(Status::Failed);
        else if (decoder.IsFinished())
            Close(Status::Ended);
    }

    // Coupe le son en cours (CA-6) ; sans effet s'il n'y en a pas.
    void Stop()
    {
        if (status == Status::Playing)
            Close(Status::Ended);
    }

    Status GetStatus() const
    {
        return status;
    }
};

#endif
