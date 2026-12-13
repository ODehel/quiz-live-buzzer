#ifndef STEREO_FRAMES_H
#define STEREO_FRAMES_H

#include <algorithm>
#include <cstddef>
#include <cstdint>

// Les échantillons partent par paquets de 128 (256 valeurs, 512 octets de pile) : un appel du pilote par échantillon coûterait
// plus que l'écriture ; non mesuré.
constexpr size_t StereoChunkSamples = 128;

// Écrit des échantillons mono sur les deux canaux d'une sortie stéréo (US-FW-021 CA-13 ; décision #188) : le haut-parleur des
// cartes V1.2 et V1.3 est sur le canal droit, celui des V1.1 sur le gauche, et rien n'oblige à choisir. `writeFrames(frames,
// frameCount)` prend des trames entrelacées (gauche, droite) sans bloquer et rend combien il en a prises ; l'écriture s'arrête à
// la première qui n'en prend pas toutes, et rend le nombre d'échantillons pris.
template <typename WriteFrames>
size_t WriteOnBothChannels(const int16_t *samples, size_t count, WriteFrames &&writeFrames)
{
    int16_t frames[StereoChunkSamples * 2];
    size_t taken = 0;
    while (taken < count)
    {
        const size_t chunk = std::min(StereoChunkSamples, count - taken);
        for (size_t index = 0; index < chunk; ++index)
        {
            frames[index * 2] = samples[taken + index];
            frames[index * 2 + 1] = samples[taken + index];
        }
        const size_t written = writeFrames(frames, chunk);
        taken += written;
        if (written < chunk)
            break;
    }
    return taken;
}

#endif
