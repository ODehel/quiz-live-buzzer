#ifndef AMPLIFIED_SOUND_PLAYER_H
#define AMPLIFIED_SOUND_PLAYER_H

#include <string>
#include "Clock.h"
#include "SoundPlayer.h"
#include "SpeakerAmplifier.h"

// Le lecteur de son qui allume l'ampli du haut-parleur pour un son et le coupe entre deux sons, contre le souffle (US-FW-021
// CA-13 ; décision #189). Il enveloppe le lecteur de la file (`SoundPlayer`). Non câblé : rien ne le construit.
class AmplifiedSoundPlayer : public SoundPlayer
{
private:
    SoundPlayer &player;
    SpeakerAmplifier &amplifier;
    Clock &clock;
    bool isOn = false;

    void SwitchOnIfOff()
    {
        if (isOn)
            return;
        amplifier.SwitchOn();
        isOn = true;
    }

public:
    AmplifiedSoundPlayer(SoundPlayer &player, SpeakerAmplifier &amplifier, Clock &clock)
        : player(player), amplifier(amplifier), clock(clock)
    {
    }

    bool Play(const std::string &soundId) override
    {
        SwitchOnIfOff();
        return player.Play(soundId);
    }

    bool PlayUrl(const std::string &url) override
    {
        SwitchOnIfOff();
        return player.PlayUrl(url);
    }

    void Stop() override
    {
        player.Stop();
    }

    bool IsPlaying() const override
    {
        return player.IsPlaying();
    }
};

#endif
