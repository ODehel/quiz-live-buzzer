#ifndef REACTION_H
#define REACTION_H

#include <string>
#include <vector>
#include "CharacterModel.h"
#include "Situation.h"

// Une réaction du personnage (US-FW-014 CA-3, CA-10) : ce qu'elle dit et le fichier de son visage, un PNG à la racine de la partition `spiffs` (`scripts/generate-reaction-images.py`).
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
// La fin du nom d'une image, qui dit son modèle : `ravi.png`, `ravi-f.png`.
inline const char *ImageEnd(CharacterModel model)
{
    switch (model)
    {
    case CharacterModel::Male:
        return ".png";
    case CharacterModel::Female:
        return "-f.png";
    }
    return "";
}

// Les réactions d'une situation (CDC §8.2), une au moins : l'une d'elles est tirée au sort. Les deux modèles ont les mêmes, chacun avec son visage (CA-9).
inline std::vector<Reaction> For(Situation situation, CharacterModel model)
{
    const std::string end = ImageEnd(model);
    switch (situation)
    {
    case Situation::RightAnswer:
        return {{"Bravo !", "ravi" + end}, {"Excellent !", "hilare" + end}, {"Magnifique !", "amoureux" + end}, {"Facile !", "malin" + end}, {"Et voilà !", "taquin" + end}};
    case Situation::WrongAnswer:
        return {{"Raté…", "decu" + end}, {"Zut !", "en-colere" + end}, {"Oh non…", "depite" + end}};
    case Situation::NoAnswer:
        return {{"Pas de réponse", "endormi" + end}};
    case Situation::Eliminated:
        break;
    }
    return {{"Aïe !", "sonne" + end}};
}
}

#endif
