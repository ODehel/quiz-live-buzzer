#ifndef ZONE_STYLE_H
#define ZONE_STYLE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include "BlinkPhase.h"
#include "ChoiceMark.h"
#include "Palette.h"
#include "ZoneGrid.h"

// Ce que l'écran marque sur les cartes : la zone en évidence, qui clignote (US-FW-016), et la zone du joueur.
// Au VOTE (US-FW-011 CA-10 à CA-12), la zone en évidence est le choix du joueur (`highlightedIsChoice`) : carte blanche, cadre et étiquette de sa couleur, rien d'estompé.
// Au RÉSULTAT (US-FW-013 CA-2 à CA-5), elle est la bonne réponse, en or ; `player` est la zone du joueur, qui porte le cadre et l'étiquette, sur sa carte blanche ou sur la carte or s'il a juste.
struct ZoneMarks
{
    std::optional<size_t> highlighted = std::nullopt;
    bool highlightedIsChoice = false;
    std::optional<size_t> player = std::nullopt;
    ChoiceMark mark = ChoiceMark::For(std::nullopt);
};

// Comment `GfxScreen` peint une carte des propositions (US-FW-011 CA-2 et CA-10, US-FW-013 CA-3 et CA-4, US-FW-015 CA-11 ; décisions #128 Q6, #129 S4, S5 et S9) : le choix se fait ici, le dessin ne fait que lire.
// Une carte est un aplat (blanc, or ou estompé) portant une pastille ronde à la lettre de la zone, puis le texte de la proposition ; la carte du choix du joueur porte en plus sa marque.
struct ZoneStyle
{
    uint32_t card;      // le fond de la carte
    uint32_t text;      // la couleur du texte de la proposition
    uint32_t badge;     // le fond de la pastille
    uint32_t badgeText; // la couleur de la lettre
    char letter;        // la lettre de la pastille : celle de la position de la zone (le texte n'a plus de préfixe « A : »)
    std::optional<ChoiceMark> choiceMark; // le cadre de 6 px à l'intérieur de la carte et l'étiquette « Ton choix » ; vide : ni l'un ni l'autre

    // `dimmedScreen` : l'écran de coupure, où tout est estompé à 40 % (US-FW-015 CA-11) et où la marque n'est pas redessinée ; `marks.highlighted` y est peinte en or estompé, vote ou résultat
    // (dette : la coupure ne retient qu'une zone). `phase` : celle du clignotement de la zone en évidence (US-FW-016 CA-9) ; à la phase éteinte, elle est une carte blanche vive, sans marque
    // si elle est le choix d'un vote, comme si rien n'était choisi (choix d'Olivier du 2026-12-19), avec la marque du joueur si elle est la bonne réponse qu'il a donnée. L'écran statique est l'état allumé.
    static ZoneStyle For(size_t zone, const ZoneMarks &marks, bool dimmedScreen = false, BlinkPhase phase = BlinkPhase::Lit)
    {
        const char letter = static_cast<char>('A' + zone);
        const bool blinking = marks.highlighted == zone;
        const bool hidden = blinking && phase == BlinkPhase::Off;
        const bool framed = !dimmedScreen && (marks.highlightedIsChoice ? blinking && !hidden : marks.player == zone);
        const std::optional<ChoiceMark> choiceMark = framed ? std::optional<ChoiceMark>{marks.mark} : std::nullopt;
        // La maquette inverse la pastille de la bonne réponse (`.card.hit .badge` : fond encre, lettre or).
        if (blinking && !marks.highlightedIsChoice && !hidden)
            return {Palette::DimmedIf(Palette::Gold, dimmedScreen), Palette::DimmedIf(Palette::Ink, dimmedScreen), Palette::DimmedIf(Palette::Ink, dimmedScreen),
                    Palette::DimmedIf(Palette::Gold, dimmedScreen), letter, choiceMark};
        // Une bonne réponse en évidence estompe les autres, pastille comprise ; la zone du joueur reste vive, c'est elle que sa marque désigne. Au vote rien ne s'estompe.
        const bool dimmed = dimmedScreen || (marks.highlighted && !marks.highlightedIsChoice && !hidden && !framed);
        return {Palette::DimmedIf(Palette::White, dimmed), Palette::DimmedIf(Palette::Ink, dimmed), Palette::DimmedIf(LetterColor(zone), dimmed), Palette::DimmedIf(Palette::Ink, dimmed),
                letter, choiceMark};
    }

private:
    static uint32_t LetterColor(size_t zone)
    {
        constexpr uint32_t colors[] = {Palette::LetterA, Palette::LetterB, Palette::LetterC, Palette::LetterD};
        return colors[zone % ZoneGrid::ZoneCount];
    }
};

#endif
