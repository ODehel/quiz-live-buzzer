#ifndef SOUND_PLAYER_H
#define SOUND_PLAYER_H

#include <string>

// Le port du lecteur de son, tel que la file (`SoundQueue`) le lit. Aucun appel ne bloque : `Play` lance la lecture et rend la main,
// la fin du son se lit par `IsPlaying` (US-FW-021 CA-10).
class SoundPlayer
{
public:
    virtual ~SoundPlayer() = default;

    // Lance le son système `soundId` ; faux si la lecture n'a pas pu démarrer (fichier absent ou illisible, US-FW-021 CA-8). Un son déjà en cours est remplacé.
    virtual bool Play(const std::string &soundId) = 0;

    // Lance le son distant de `url`, telle que le hub l'a donnée (son d'une question, US-FW-021 CA-7) ; mêmes règles que `Play`.
    virtual bool PlayUrl(const std::string &url) = 0;

    // Coupe le son en cours ; sans effet s'il n'y en a pas. `IsPlaying` rend faux ensuite.
    virtual void Stop() = 0;

    // Vrai tant qu'un son lancé par `Play` n'est ni fini ni coupé.
    virtual bool IsPlaying() const = 0;
};

#endif
