#ifndef COLORED_TEXT_H
#define COLORED_TEXT_H

#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>
#include "GlyphFilter.h"
#include "Palette.h"

// Un morceau de texte d'une seule couleur (RVB 888, un nom de `Palette`).
struct TextSegment
{
    std::string text;
    uint32_t color = Palette::White;

    bool operator==(const TextSegment &other) const
    {
        return text == other.text && color == other.color;
    }
};

// Un texte fait de segments (décision #129 S3) : les lettres de l'en-tête d'un résultat MCQ, « Raté… » et « Éliminé pour cette question » n'ont pas la même couleur dans un même texte.
// Un texte sans couleur (une chaîne) est un seul segment blanc ; la conversion est implicite pour que les écrans d'une seule couleur restent écrits comme avant.
// `GfxScreen` met en page `Plain()` (`TextLayout`) puis dessine, pour chaque ligne, les morceaux que `Split` lui rend : il ne fait aucun calcul de couleur.
class ColoredText
{
private:
    std::vector<TextSegment> segments;

public:
    ColoredText() = default;

    ColoredText(const char *text) : ColoredText(std::string(text))
    {
    }

    ColoredText(const std::string &text)
    {
        if (!text.empty())
            segments.push_back({text, Palette::White});
    }

    ColoredText(std::initializer_list<TextSegment> segments) : segments(segments)
    {
    }

    explicit ColoredText(std::vector<TextSegment> segments) : segments(std::move(segments))
    {
    }

    const std::vector<TextSegment> &Segments() const
    {
        return segments;
    }

    std::string Plain() const
    {
        std::string plain;
        for (const TextSegment &segment : segments)
            plain += segment.text;
        return plain;
    }

    bool empty() const
    {
        return Plain().empty();
    }

    // Le même texte sans les codes que la police ne dessine pas (`GlyphFilter`, comme `TextLayout`) : à faire avant de mettre en page `Plain()`, pour que `Split` retrouve les lignes.
    ColoredText WithoutMissingGlyphs() const
    {
        ColoredText filtered;
        for (const TextSegment &segment : segments)
            filtered.segments.push_back({GlyphFilter::ReplaceCodesWithoutGlyph(segment.text), segment.color});
        return filtered;
    }

    // Les morceaux de chaque ligne, dans l'ordre. `lines` sont celles de la mise en page de `Plain()` : chacune s'y retrouve, après la précédente, et la mise en page peut avoir
    // retiré le saut de ligne ou l'espace où elle a coupé, que le morceau ne reprend donc pas.
    std::vector<std::vector<TextSegment>> Split(const std::vector<std::string> &lines) const
    {
        const std::string plain = Plain();
        std::vector<std::vector<TextSegment>> pieces;
        size_t cursor = 0;
        for (const std::string &line : lines)
        {
            size_t begin = cursor;
            size_t end = cursor;
            for (size_t start = cursor; start < plain.size(); ++start)
            {
                if (MatchEnd(plain, start, line, end))
                {
                    begin = start;
                    break;
                }
            }
            pieces.push_back(PiecesBetween(begin, end));
            cursor = end;
        }
        return pieces;
    }

private:
    // Une espace de `line` recouvre une suite d'espaces ou de sauts de ligne de `plain` : la mise en page les réduit à une seule. `end` est l'octet qui suit la ligne retrouvée.
    static bool MatchEnd(const std::string &plain, size_t start, const std::string &line, size_t &end)
    {
        size_t position = start;
        for (const char expected : line)
        {
            if (expected == ' ')
            {
                if (position >= plain.size() || !IsBlank(plain[position]))
                    return false;
                while (position < plain.size() && IsBlank(plain[position]))
                    ++position;
            }
            else
            {
                if (position >= plain.size() || plain[position] != expected)
                    return false;
                ++position;
            }
        }
        end = position;
        return true;
    }

    static bool IsBlank(char c)
    {
        return c == ' ' || c == '\n';
    }

    // Les parties des segments qui recouvrent les octets [begin, end) du texte entier.
    std::vector<TextSegment> PiecesBetween(size_t begin, size_t end) const
    {
        std::vector<TextSegment> pieces;
        size_t segmentBegin = 0;
        for (const TextSegment &segment : segments)
        {
            const size_t segmentEnd = segmentBegin + segment.text.size();
            const size_t from = begin > segmentBegin ? begin : segmentBegin;
            const size_t to = end < segmentEnd ? end : segmentEnd;
            if (from < to)
                pieces.push_back({segment.text.substr(from - segmentBegin, to - from), segment.color});
            segmentBegin = segmentEnd;
        }
        return pieces;
    }
};

inline bool operator==(const ColoredText &left, const ColoredText &right)
{
    return left.Segments() == right.Segments();
}

inline bool operator!=(const ColoredText &left, const ColoredText &right)
{
    return !(left == right);
}

#endif
