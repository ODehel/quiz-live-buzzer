#ifndef BUFFERED_SAMPLE_OUTPUT_H
#define BUFFERED_SAMPLE_OUTPUT_H

#include <cstddef>
#include <cstdint>
#include "Clock.h"
#include "SampleBacklog.h"
#include "SampleOutput.h"
#include "Speaker.h"
#include "SpeakerTail.h"
#include "SpeakerVolume.h"

// La sortie des échantillons vers le haut-parleur (US-FW-021 CA-10, CA-12, CA-13 ; décision #184) : un tampon circulaire de
// taille fixe, que `Write` remplit sans bloquer et que chaque tour (`Advance`) vide dans le haut-parleur, autant qu'il prend sans
// bloquer. Un son ne part qu'une fois le haut-parleur plein, ou le son arrivé en entier (`Finish`) : un
// retard du réseau ou de la tâche du son ne le hache pas. `PendingSamples` compte ce qui attend dans le tampon et ce que le haut-parleur a pris sans l'avoir encore joué
// (`SpeakerTail`) : un son n'est fini qu'une fois entendu. Chaque échantillon écrit est ramené au volume, en pourcentage de la pleine
// échelle (`SpeakerVolumePercent` par défaut, constat 5).
class BufferedSampleOutput : public SampleOutput, public SampleBacklog
{
public:
    // 2 048 échantillons (4 Kio) : 43 ms à 48 kHz, 128 ms à 16 kHz, en plus de ce que garde le haut-parleur ; non mesuré.
    static constexpr size_t capacity = 2048;

private:
    Speaker &speaker;
    Clock &clock;
    const uint8_t volumePercent;
    int16_t samples[capacity] = {};
    size_t oldest = 0;
    size_t count = 0;
    SpeakerTail tail;

    void StartUnlessStarted()
    {
        if (tail.IsStarted())
            return;
        speaker.Play();
        tail.Start(clock.NowMilliseconds());
    }

public:
    BufferedSampleOutput(Speaker &speaker, Clock &clock, uint8_t volumePercent = SpeakerVolumePercent)
        : speaker(speaker), clock(clock), volumePercent(volumePercent)
    {
    }

    size_t FreeSamples() const override
    {
        return capacity - count;
    }

    // Sans place, l'échantillon est perdu (hors contrat : `FreeSamples` ne la promettait pas).
    void Write(int16_t sample) override
    {
        if (count == capacity)
            return;
        samples[(oldest + count++) % capacity] = static_cast<int16_t>(sample * volumePercent / 100);
    }

    void SetSampleRate(uint32_t sampleRate) override
    {
        speaker.Prepare(sampleRate);
        tail.Prepare(sampleRate);
    }

    size_t PendingSamples() const override
    {
        return count + tail.Remaining(clock.NowMilliseconds());
    }

    void Discard() override
    {
        count = 0;
        tail.Forget();
        speaker.Silence();
    }

    void Finish() override
    {
        if (PendingSamples() > 0)
            StartUnlessStarted();
    }

    void Advance() override
    {
        // Ce qui attend tient en deux morceaux au plus : jusqu'à la fin du tampon, puis depuis son début.
        while (count > 0)
        {
            const size_t contiguous = count < capacity - oldest ? count : capacity - oldest;
            const size_t taken = speaker.TakeWithoutWaiting(samples + oldest, contiguous);
            oldest = (oldest + taken) % capacity;
            count -= taken;
            tail.OnTaken(taken, clock.NowMilliseconds());
            if (taken < contiguous)
            {
                StartUnlessStarted();
                return;
            }
        }
    }
};

#endif
