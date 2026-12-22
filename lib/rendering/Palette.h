#ifndef PALETTE_H
#define PALETTE_H

#include <array>
#include <cstddef>
#include <cstdint>

// La palette des maquettes (`docs/mockups/mockup.css`, décisions #128 et #129) en RVB 888 : LovyanGFX reçoit un `uint32_t` et le tronque en RVB 565.
// `GfxScreen` ne choisit aucune teinte lui-même : il lit ce nom, ou un style de `ZoneStyle` / `BannerStyle`.
namespace Palette
{
    inline constexpr uint32_t Background = 0x5228D4; // fond uni (milieu du dégradé de la maquette) : tout l'écran, intérieur des anneaux et pied du podium compris
    inline constexpr uint32_t TopBar = 0x25107F;     // bandeau du haut, sans trait
    inline constexpr uint32_t Header = 0x4A27D6;     // en-têtes et bandeaux sobres
    inline constexpr uint32_t White = 0xFFFFFF;
    inline constexpr uint32_t Gold = 0xFFD23F;       // état allumé : zone choisie, bonne réponse, « Validé »
    inline constexpr uint32_t Lavender = 0xD9CCFF;   // lignes secondaires
    inline constexpr uint32_t Red = 0xE8174F;        // « Raté », cadre de la réponse fausse, bandeau de coupure, disque du bouton
    inline constexpr uint32_t Pink = 0xFF8FA6;       // anneaux et icônes d'échec, réponse du joueur
    inline constexpr uint32_t Silver = 0xD9DCEC;     // marche 2 du podium
    inline constexpr uint32_t Orange = 0xFF9A2E;     // marche 3 du podium
    inline constexpr uint32_t Ink = 0x1B1058;        // texte sur or ou sur blanc, à la place du noir
    inline constexpr uint32_t ButtonHighlight = 0xFF6A6A; // reflet du bouton rouge en relief (`#ff6a6a`, décision #129 S7)
    inline constexpr uint32_t CountdownTrack = 0x8E6DF7; // la part écoulée de l'anneau du chrono (`--track`)
    inline constexpr uint32_t LetterA = 0x1EC3FF;    // pastilles des propositions (`--letter-a` à `--letter-d`, décision #129 S5)
    inline constexpr uint32_t LetterB = 0xFF5FAE;
    inline constexpr uint32_t LetterC = Orange;      // `--letter-c` est l'orange du podium
    inline constexpr uint32_t LetterD = 0x2FD68A;

    // Le nombre de places d'arrivée rendues : première, deuxième et troisième. Écrit ici seulement ; le podium (US-FW-018 CA-2), le classement intermédiaire (US-FW-017 CA-3) et leurs couleurs le lisent.
    inline constexpr size_t PlaceCount = 3;

    // La couleur d'une place d'arrivée, de la première à la troisième : les marches du podium (US-FW-018 CA-9) et les cercles de rang du classement intermédiaire (US-FW-017 CA-9).
    inline constexpr std::array<uint32_t, PlaceCount> PlaceColors = {Gold, Silver, Orange};

    // Les dix couleurs du joueur (charte § 3, `--buzzer-1` à `--buzzer-10` d'Angular) : la couleur N est celle du compte `quiz_buzzer_NN` (US-FW-009 CA-9, `PlayerColor`).
    inline constexpr std::array<uint32_t, 10> PlayerColors = {0x4DD4E8, 0x5B8DEF, 0x9D6BFF, 0xFF4D8F, 0xFF7A59, 0xFBBF24, 0xA3E635, 0x4ADE80, 0x34D399, 0x7C5CF5};

    // L'opacité unique des teintes estompées (décision #129 S4 : le 0,45 de `.prompt.dim` est ramené à 0,4).
    inline constexpr int DimmedPercent = 40;

    // `foreground` à `percent` % sur `background`, canal par canal, arrondi au plus proche : (f x p + b x (100 - p) + 50) / 100.
    // La dalle n'a pas d'alpha : une teinte « à x % » est un mélange calculé, jamais une transparence.
    constexpr uint32_t Mix(uint32_t foreground, uint32_t background, int percent)
    {
        uint32_t mixed = 0;
        for (int shift = 16; shift >= 0; shift -= 8)
        {
            const int front = static_cast<int>((foreground >> shift) & 0xFF);
            const int back = static_cast<int>((background >> shift) & 0xFF);
            mixed |= static_cast<uint32_t>((front * percent + back * (100 - percent) + 50) / 100) << shift;
        }
        return mixed;
    }

    // Le fond d'une ligne du classement intermédiaire (blanc à 14 % de la maquette, `.row`), mélangé de la même façon.
    inline constexpr uint32_t RankingRow = Mix(White, Background, 14);

    // Le cercle de rang neutre du classement intermédiaire (blanc à 22 % de la maquette, `.pos`) : le blanc mélangé au fond, comme les teintes estompées (un mélange précalculé sur `#5228d4`, la dalle n'a pas d'alpha).
    inline constexpr uint32_t NeutralCircle = Mix(White, Background, 22);

    // La teinte estompée : le fond étant uni, une seule valeur par teinte (le blanc donne `#977ee5`).
    constexpr uint32_t Dimmed(uint32_t color)
    {
        return Mix(color, Background, DimmedPercent);
    }

    // Le blanc estompé, celui des textes et titres de l'écran de coupure et du titre de « X a buzzé ».
    inline constexpr uint32_t DimmedWhite = Dimmed(White);

    // La teinte d'un écran vivant, ou estompée sur l'écran de coupure (`dimmed`).
    constexpr uint32_t DimmedIf(uint32_t color, bool dimmed)
    {
        return dimmed ? Dimmed(color) : color;
    }
}

#endif
