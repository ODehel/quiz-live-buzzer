#ifndef SOUND_MOCKS_H
#define SOUND_MOCKS_H

#include <algorithm>
#include <string>
#include <vector>
#include "SoundPlayer.h"

// Lecteur factice : garde les sons lancés dans l'ordre, un son dure jusqu'à `Finish` ou `Stop`, un identifiant de `failing` ne démarre pas.
class FakeSoundPlayer : public SoundPlayer
{
private:
    bool playing = false;

public:
    std::vector<std::string> attempts;
    std::vector<std::string> failing;
    int stops = 0;

    bool Play(const std::string &soundId) override
    {
        attempts.push_back(soundId);
        playing = std::find(failing.begin(), failing.end(), soundId) == failing.end();
        return playing;
    }

    void Stop() override
    {
        stops++;
        playing = false;
    }

    bool IsPlaying() const override
    {
        return playing;
    }

    void Finish()
    {
        playing = false;
    }
};

#endif
