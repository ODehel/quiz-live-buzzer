#ifndef STREAMING_SOUND_PLAYER_H
#define STREAMING_SOUND_PLAYER_H

#include <string>
#include "JingleDownloader.h"
#include "SampleBacklog.h"
#include "SoundPlayer.h"

// Le lecteur de son du buzzer (US-FW-021) : joue le son d'une `url` (jingle, son d'une question) par le `JingleDownloader`
// qu'il reçoit, vers la sortie dont il lit ce qui attend (`SampleBacklog`, décision #184). Un son demandé remplace celui en
// cours, dont le flux est fermé et la sortie vidée d'abord (CA-6). Le son est en cours tant que le téléchargement l'est, ou que
// des échantillons attendent dans la sortie : fini et joué, ou en échec, il ne l'est plus et la file passe au suivant, sans
// relance (CA-8). Aucun son système n'est encore lu (CA-11, F3) : `Play` rend faux, comme pour un fichier absent (CA-8).
class StreamingSoundPlayer : public SoundPlayer
{
private:
    JingleDownloader &downloader;
    SampleBacklog &backlog;

    // Un son demandé remplace celui en cours (CA-6) ; un son fini n'est pas coupé : ce que le haut-parleur en garde encore se
    // joue (CA-3).
    void StopTheSoundInProgress()
    {
        if (IsPlaying())
            Stop();
    }

public:
    StreamingSoundPlayer(JingleDownloader &downloader, SampleBacklog &backlog) : downloader(downloader), backlog(backlog)
    {
    }

    bool Play(const std::string &) override
    {
        StopTheSoundInProgress();
        return false;
    }

    // Faux si le son n'a pas pu démarrer : sans jeton accepté par le hub, aucun `GET` ne part (CA-12, constat 20).
    bool PlayUrl(const std::string &url) override
    {
        StopTheSoundInProgress();
        downloader.Start(url);
        return downloader.GetStatus() != JingleDownloader::Status::Failed;
    }

    // Ferme le flux du son en cours et jette ce qui attend dans la sortie (CA-5, CA-6).
    void Stop() override
    {
        downloader.Stop();
        backlog.Discard();
    }

    // Un tour de `loop()` : avance le son en cours d'un pas, puis pousse la sortie vers le haut-parleur, sans bloquer (CA-10). Le
    // téléchargement terminé, la sortie n'attend plus rien pour jouer ce qui est arrivé.
    void Advance()
    {
        downloader.Advance();
        backlog.Advance();
        if (downloader.GetStatus() != JingleDownloader::Status::Playing)
            backlog.Finish();
    }

    bool IsPlaying() const override
    {
        return downloader.GetStatus() == JingleDownloader::Status::Playing || backlog.PendingSamples() > 0;
    }
};

#endif
