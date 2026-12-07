#ifndef SYSTEM_SOUNDS_H
#define SYSTEM_SOUNDS_H

#include <array>
#include <string>

// Le catalogue des dix `sound_id` du hub (US-018 du hub, US-FW-021 CA-1), casse exacte : un autre texte n'est pas un son système.
namespace SystemSounds
{
constexpr const char *waiting = "WAITING";
constexpr const char *suspense = "SUSPENSE";

constexpr std::array<const char *, 10> catalogue = {"BUZZ_PRESSED", "BUZZ_LOCKED", "BUZZ_INVALIDATED", "CORRECT_ANSWER", "WRONG_ANSWER",
                                                    "TIMER_END", "GAME_START", "GAME_END", waiting, suspense};

inline bool IsInCatalogue(const std::string &soundId)
{
    for (const char *known : catalogue)
        if (soundId == known)
            return true;
    return false;
}

// L'ambiance (US-FW-021 CA-4) : seuls `WAITING` et `SUSPENSE` sont coupés par un autre son.
inline bool IsAmbience(const std::string &soundId)
{
    return soundId == waiting || soundId == suspense;
}
}

#endif
