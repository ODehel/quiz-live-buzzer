#ifndef REACTION_H
#define REACTION_H

#include <string>
#include <vector>
#include "Situation.h"

// Une réaction du personnage (US-FW-014 CA-3, CA-10) : ce qu'elle dit et le fichier de son visage, un PNG à la racine de la partition `spiffs` (`scripts/generate-reaction-images.py`).
// Personnage masculin, celui d'un buzzer qui n'a jamais reçu de réglage (CA-9) ; le féminin viendra avec le champ `character` de l'appairage.
struct Reaction
{
    std::string label;
    std::string image;

    bool operator==(const Reaction &other) const
    {
        return label == other.label && image == other.image;
    }
};

namespace Reactions
{
inline const std::vector<Reaction> &For(Situation)
{
    static const std::vector<Reaction> none{{"", ""}};
    return none;
}
}

#endif
