#ifndef AMPLIFIED_SOUND_PLAYER_H
#define AMPLIFIED_SOUND_PLAYER_H

#include <string>
#include "Clock.h"
#include "SoundPlayer.h"
#include "SpeakerAmplifier.h"

// Le lecteur de son qui allume l'ampli du haut-parleur pour un son et le coupe entre deux sons, contre le souffle (US-FW-021
// CA-13 ; décision #189). Il enveloppe le lecteur de la file (`SoundPlayer`).
class AmplifiedSoundPlayer : public SoundPlayer
{
private:
    SoundPlayer &player;
    SpeakerAmplifier &amplifier;
    Clock &clock;
    bool isOn = false;
    bool isOver = false;
    unsigned long overSince = 0;

    // Le son est déjà entendu quand le lecteur le dit fini (`SpeakerTail`) : ce délai couvre l'écart de cette estimation et évite de
    // rallumer l'ampli entre deux sons de suite ; non mesuré.
    static constexpr unsigned long graceMilliseconds = 150;

    // Un ampli qui ne répond pas n'est pas dit allumé : le son suivant retente l'allumage, sans réessai avant (choix d'Olivier du
    // 2026-12-13).
    void SwitchOnIfOff()
    {
        if (!isOn)
            isOn = amplifier.SwitchOn();
    }

    // Un son demandé arrête le compte du délai de grâce, que le lecteur le démarre ou non.
    void PrepareForASound()
    {
        isOver = false;
        SwitchOnIfOff();
    }

public:
    AmplifiedSoundPlayer(SoundPlayer &player, SpeakerAmplifier &amplifier, Clock &clock)
        : player(player), amplifier(amplifier), clock(clock)
    {
    }

    bool Play(const std::string &soundId) override
    {
        PrepareForASound();
        return player.Play(soundId);
    }

    bool PlayUrl(const std::string &url) override
    {
        PrepareForASound();
        return player.PlayUrl(url);
    }

    void Stop() override
    {
        player.Stop();
    }

    // Un tour de `loop()` : coupe l'ampli une fois le son fini depuis le délai de grâce.
    void Advance()
    {
        if (!isOn)
            return;
        if (player.IsPlaying())
        {
            isOver = false;
            return;
        }
        const unsigned long now = clock.NowMilliseconds();
        if (!isOver)
        {
            isOver = true;
            overSince = now;
        }
        if (now - overSince < graceMilliseconds)
            return;
        amplifier.SwitchOff();
        isOn = false;
        isOver = false;
    }

    bool IsPlaying() const override
    {
        return player.IsPlaying();
    }
};

#endif
