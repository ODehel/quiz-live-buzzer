#ifndef TEXT_AREA_H
#define TEXT_AREA_H

// La marge que `GfxScreen::DrawTextIn` retire de chaque côté d'une zone de texte : les mises en page qui préparent une zone pour ce dessin (`ChoiceCardLayout`, `QuestionTitleLayout`) la lisent ici.
namespace TextArea
{
    inline constexpr int Margin = 10;
}

#endif
