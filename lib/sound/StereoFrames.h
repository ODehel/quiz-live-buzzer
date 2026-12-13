#ifndef STEREO_FRAMES_H
#define STEREO_FRAMES_H

#include <cstddef>
#include <cstdint>

// Écrit des échantillons mono sur les deux canaux d'une sortie stéréo (US-FW-021 CA-13 ; décision #188) : le haut-parleur des
// cartes V1.2 et V1.3 est sur le canal droit, celui des V1.1 sur le gauche, et rien n'oblige à choisir.
template <typename WriteFrames>
size_t WriteOnBothChannels(const int16_t *samples, size_t count, WriteFrames &&writeFrames)
{
    size_t taken = 0;
    while (taken < count)
    {
        const int16_t frame[2] = {samples[taken], samples[taken]};
        if (writeFrames(frame, 1) == 0)
            break;
        ++taken;
    }
    return taken;
}

#endif
