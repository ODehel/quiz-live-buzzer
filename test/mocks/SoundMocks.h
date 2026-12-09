#ifndef SOUND_MOCKS_H
#define SOUND_MOCKS_H

#include <algorithm>
#include <string>
#include <vector>
#include "SoundPlayer.h"

// Lecteur factice : garde les sons lancés dans l'ordre (`attempts` : sons système et `url` mêlés ; `urlAttempts` : les `url` seules), un son dure jusqu'à `Finish` ou `Stop`,
// un identifiant ou une `url` de `failing` ne démarre pas.
class FakeSoundPlayer : public SoundPlayer
{
private:
    bool playing = false;

public:
    std::vector<std::string> attempts;
    std::vector<std::string> urlAttempts;
    std::vector<std::string> failing;
    int stops = 0;

    bool Play(const std::string &soundId) override
    {
        attempts.push_back(soundId);
        playing = std::find(failing.begin(), failing.end(), soundId) == failing.end();
        return playing;
    }

    bool PlayUrl(const std::string &url) override
    {
        urlAttempts.push_back(url);
        return Play(url);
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
