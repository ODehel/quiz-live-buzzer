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
// Les réactions d'une situation (CDC §8.2), une au moins : l'une d'elles est tirée au sort.
inline const std::vector<Reaction> &For(Situation situation)
{
    static const std::vector<Reaction> rightAnswer{{"Bravo !", "ravi.png"}, {"Excellent !", "hilare.png"}, {"Magnifique !", "amoureux.png"}, {"Facile !", "malin.png"}, {"Et voilà !", "taquin.png"}};
    static const std::vector<Reaction> wrongAnswer{{"Raté…", "decu.png"}, {"Zut !", "en-colere.png"}, {"Oh non…", "depite.png"}};
    static const std::vector<Reaction> noAnswer{{"Pas de réponse", "endormi.png"}};
    static const std::vector<Reaction> eliminated{{"Aïe !", "sonne.png"}};
    switch (situation)
    {
    case Situation::RightAnswer:
        return rightAnswer;
    case Situation::WrongAnswer:
        return wrongAnswer;
    case Situation::NoAnswer:
        return noAnswer;
    case Situation::Eliminated:
        break;
    }
    return eliminated;
}
}

#endif
