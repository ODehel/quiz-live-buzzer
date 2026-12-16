#ifndef EXPECTED_TEXTS_H
#define EXPECTED_TEXTS_H

#include <string>
#include "ColoredText.h"
#include "Palette.h"

// Les textes coloriés que les producteurs d'écran doivent rendre (décision #129 S3), écrits une fois pour les suites qui comparent un écran entier.
// `test_rendering` les écrit segment par segment : c'est lui qui fige les couleurs.
namespace ExpectedTexts
{
    // « Bonne réponse : B » (B en or) et, si le joueur a répondu, `separator` puis « Votre réponse : C » (C en or si elle égale la bonne réponse, en rose sinon, décision #226). `player` vide : pas de réponse du joueur.
    inline ColoredText McqResult(const std::string &correct, const std::string &player, const std::string &separator)
    {
        ColoredText text{{"Bonne réponse : ", Palette::White}, {correct, Palette::Gold}};
        if (player.empty())
            return text;
        return ColoredText{{"Bonne réponse : ", Palette::White}, {correct, Palette::Gold}, {separator + "Votre réponse : ", Palette::White}, {player, player == correct ? Palette::Gold : Palette::Pink}};
    }

    // L'en-tête sur une ligne.
    inline ColoredText McqResultHeader(const std::string &correct, const std::string &player = "")
    {
        return McqResult(correct, player, " · ");
    }

    // Le texte plein écran en deux lignes, quand aucune proposition n'est retenue.
    inline ColoredText McqResultWithoutZones(const std::string &correct, const std::string &player = "")
    {
        return McqResult(correct, player, "\n");
    }

    // « Raté… » en rose puis « Éliminé pour cette question » en lavande, sur deux lignes.
    inline ColoredText Elimination()
    {
        return ColoredText{{"Raté…\n", Palette::Pink}, {"Éliminé pour cette question", Palette::Lavender}};
    }
}

#endif
