#ifndef STREAMING_SOUND_PLAYER_H
#define STREAMING_SOUND_PLAYER_H

#include <string>
#include "JingleDownloader.h"
#include "SoundPlayer.h"

class StreamingSoundPlayer : public SoundPlayer
{
private:
    JingleDownloader &downloader;

public:
    explicit StreamingSoundPlayer(JingleDownloader &downloader) : downloader(downloader)
    {
    }

    bool Play(const std::string &) override
    {
        downloader.Stop();
        return false;
    }

    bool PlayUrl(const std::string &url) override
    {
        downloader.Stop();
        downloader.Start(url);
        return downloader.GetStatus() != JingleDownloader::Status::Failed;
    }

    void Stop() override
    {
        downloader.Stop();
    }

    void Advance()
    {
        downloader.Advance();
    }

    bool IsPlaying() const override
    {
        return downloader.GetStatus() == JingleDownloader::Status::Playing;
    }
};

#endif
