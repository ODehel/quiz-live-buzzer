#ifndef TEXT_AREA_H
#define TEXT_AREA_H

// La marge de 10 px laissée libre sur chaque bord de la dalle ou de la zone : celle que `GfxScreen::DrawTextIn` retire de chaque côté d'une zone de texte, et celle des dessins posés
// contre un bord (nom et icône de liaison du bandeau du haut, texte et coche d'un bandeau, points des tentatives). `GfxScreen` et les mises en page qui préparent une zone ou un texte
// pour ces dessins (`ChoiceCardLayout`, `QuestionTitleLayout`, `PodiumLayout`, `StatusBannerText`, `TopBarName`) la lisent ici.
namespace TextArea
{
    inline constexpr int Margin = 10;
}

#endif
