#ifndef CHARACTER_MODEL_H
#define CHARACTER_MODEL_H

#include <optional>
#include <string>

// Le modèle du personnage des réactions (US-FW-014 CA-9), un réglage du buzzer fait à l'appairage (US-FW-024).
enum class CharacterModel
{
    Male,
    Female,
};

// Son nom dans le JSON : le bloc enregistré et l'écriture `configuration` du contrat Bluetooth.
inline const char *CharacterModelName(CharacterModel model)
{
    switch (model)
    {
    case CharacterModel::Male:
        return "male";
    case CharacterModel::Female:
        return "female";
    }
    return "";
}

// Le modèle de ce nom, écrit exactement ainsi ; sans valeur pour tout autre texte.
inline std::optional<CharacterModel> CharacterModelNamed(const std::string &name)
{
    for (const CharacterModel model : {CharacterModel::Male, CharacterModel::Female})
        if (name == CharacterModelName(model))
            return model;
    return std::nullopt;
}

#endif
