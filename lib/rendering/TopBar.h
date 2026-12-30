#ifndef TOP_BAR_H
#define TOP_BAR_H

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include "PlayerColor.h"

// Le bandeau du haut d'un écran (CDC §8.2, habillage commun) : dit *quoi* montrer, jamais comment le dessiner.
// Le nom du joueur à gauche, « Buzz’O’Live » au centre, la liaison avec le hub à droite (US-FW-009 CA-8) : « liée », ou « coupée » (`linkCut`).
// Il est visible sur chaque écran qui s'affiche (US-FW-009 CA-3), l'écran de refus du login compris (US-FW-015 CA-9) : il n'a pas d'état « caché » (supprimé par la décision #173 ; visible partout : décision #73).
struct TopBar
{
    // Hauteur du bandeau, trait de séparation compris : la dalle moins cette hauteur est la place du contenu (US-FW-009 CA-6 et CA-7).
    // `GfxScreen` le dessine, `TappableZonesScreen` découpe les zones tactiles dessous.
    static constexpr int Height = 60;

    std::string playerName;
    bool linkCut = false;
    // La couleur du joueur, déduite du compte (`PlayerColor`, US-FW-009 CA-9) : une pastille devant le nom ; aucune pour un compte hors des dix du hub.
    std::optional<uint32_t> playerColor = std::nullopt;
    // Le compte du buzzer (`username` du dernier `auth_success`), jamais dessiné : `intermediate_ranking` y reconnaît la ligne du joueur (US-FW-017 CA-4). Vide : aucun compte reçu.
    std::string account = "";

    // Liaison « liée » : un bandeau naît d'un `auth_success`.
    static TopBar ForPlayer(std::string name)
    {
        return TopBar{std::move(name)};
    }

    // Le bandeau d'un compte (US-FW-009 CA-1 et CA-9) : nom = le compte, liaison « liée », couleur du joueur = celle du compte (`PlayerColor`, aucune hors des dix comptes du hub).
    static TopBar ForAccount(std::string account)
    {
        const std::optional<uint32_t> color = PlayerColor::ForAccount(account);
        TopBar topBar = ForPlayer(account).WithPlayerColor(color);
        topBar.account = std::move(account);
        return topBar;
    }

    TopBar WithLinkCut() const
    {
        TopBar cut = *this;
        cut.linkCut = true;
        return cut;
    }

    TopBar WithPlayerColor(std::optional<uint32_t> color) const
    {
        TopBar colored = *this;
        colored.playerColor = color;
        return colored;
    }

    TopBar WithPlayerName(std::string name) const
    {
        TopBar named = *this;
        named.playerName = std::move(name);
        return named;
    }

    bool operator==(const TopBar &other) const
    {
        return playerName == other.playerName && linkCut == other.linkCut && playerColor == other.playerColor && account == other.account;
    }
};

#endif
