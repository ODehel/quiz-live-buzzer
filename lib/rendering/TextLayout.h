#ifndef TEXT_LAYOUT_H
#define TEXT_LAYOUT_H

#include <algorithm>
#include <optional>
#include <string>
#include <vector>
#include "EllipsizedText.h"
#include "GlyphFilter.h"
#include "TextMeasurer.h"
#include "Utf8.h"

struct TextLines
{
    int size;
    std::vector<std::string> lines;
    bool cut = false; // le texte ne tenait pas à la plus petite taille : les lignes sont les premières, la dernière finit par « … »
};

// Place un texte sur une zone d'écran : choisit la plus grande taille de police pour laquelle
// le texte, coupé aux espaces, tient en hauteur sans qu'aucun mot soit coupé à la lettre, puis rend les lignes à dessiner.
// Si aucune taille ne garde tous les mots entiers en tenant en hauteur, la plus grande qui tient en hauteur est gardée,
// mot coupé à la lettre (US-FW-008 CA-2 et CA-3).
// Les largeurs et hauteurs sont celles du TextMeasurer, en pixels.
// Au-delà de ce que la plus petite taille peut contenir, le texte garde cette taille et ses lignes qui tiennent en hauteur ; la dernière finit par « … » (CA-7).
// Les codes que la police n'a pas sont remplacés par un `?` avant la mise en page (voir `GlyphFilter`) : les lignes rendues
// sont celles que `GfxScreen` dessine, la mesure et le dessin voient donc le même texte.
// Ce que `Compute` cherche d'abord : la plus grande taille (`LargestSize`, le CA-2) ou, parmi les tailles qui gardent chaque mot entier et tiennent en hauteur, le moins de lignes (`FewestLines`),
// la plus grande taille départageant deux tailles de même nombre de lignes. Sans taille qui garde les mots entiers, les deux font de même (CA-3).
enum class LinePreference
{
    LargestSize,
    FewestLines
};

class TextLayout
{
private:
    const TextMeasurer &measurer;
    int areaWidth;
    int areaHeight;

public:
    TextLayout(const TextMeasurer &measurer, int areaWidth, int areaHeight)
        : measurer(measurer), areaWidth(areaWidth), areaHeight(areaHeight)
    {
    }

    TextLines Compute(const std::string &rawText, LinePreference preference = LinePreference::LargestSize) const
    {
        const std::string text = GlyphFilter::ReplaceCodesWithoutGlyph(rawText);
        const int smallest = measurer.SizeCount() - 1;
        std::optional<TextLines> largestThatFitsInHeight;
        std::optional<TextLines> fewestLinesWithWholeWords;
        for (int size = 0; size <= smallest; ++size)
        {
            std::vector<std::string> lines = Wrap(text, size);
            if (static_cast<int>(lines.size()) * measurer.LineHeight(size) > areaHeight)
                continue;
            if (EveryWordFits(text, size))
            {
                if (preference == LinePreference::LargestSize)
                    return TextLines{size, lines};
                if (!fewestLinesWithWholeWords || lines.size() < fewestLinesWithWholeWords->lines.size())
                    fewestLinesWithWholeWords = TextLines{size, lines};
            }
            else if (!largestThatFitsInHeight)
                largestThatFitsInHeight = TextLines{size, lines};
        }
        if (fewestLinesWithWholeWords)
            return *fewestLinesWithWholeWords;
        return largestThatFitsInHeight ? *largestThatFitsInHeight : CutToTheHeight(Wrap(text, smallest), smallest);
    }

    // Un saut de ligne (`\n`) termine la ligne en cours ; chaque partie qu'il sépare est ensuite coupée
    // comme un texte à part (voir `WrapParagraph`). Une partie vide (sauts consécutifs, saut au début ou à la fin
    // du texte) n'ajoute aucune ligne, comme les espaces en trop.
    std::vector<std::string> Wrap(const std::string &text, int size) const
    {
        std::vector<std::string> lines;
        for (const std::string &paragraph : Paragraphs(text))
            for (const std::string &line : WrapParagraph(paragraph, size))
                lines.push_back(line);
        return lines;
    }

private:
    // Le texte ne tient en hauteur à aucune taille : il garde la plus petite et ses premières lignes, celles qui tiennent (une au moins),
    // et la dernière finit par « … » sans dépasser la largeur (US-FW-008 CA-7).
    TextLines CutToTheHeight(std::vector<std::string> lines, int size) const
    {
        const size_t room = std::max(1, areaHeight / measurer.LineHeight(size));
        if (lines.size() <= room)
            return TextLines{size, lines};
        lines.resize(room);
        lines.back() = EllipsizedText::Fit(measurer, size, lines.back() + EllipsizedText::Ellipsis, areaWidth);
        return TextLines{size, lines, true};
    }

    // Les parties du texte séparées par un saut de ligne (`\n`), dans l'ordre ; une partie peut être vide.
    static std::vector<std::string> Paragraphs(const std::string &text)
    {
        std::vector<std::string> paragraphs;
        size_t start = 0;
        while (true)
        {
            const size_t feed = text.find('\n', start);
            paragraphs.push_back(text.substr(start, feed == std::string::npos ? std::string::npos : feed - start));
            if (feed == std::string::npos)
                return paragraphs;
            start = feed + 1;
        }
    }

    // Coupe aux espaces, ligne par ligne, sans dépasser la largeur de la zone ; un mot plus large
    // qu'une ligne est coupé (au moins un caractère par ligne). Un caractère UTF-8 n'est jamais coupé en deux.
    // Un signe de ponctuation haute ou un symbole de nombre (« ? ! : ; » ) % € … ») ne commence pas une ligne : il emmène avec lui le mot qui
    // le précède, sauf si ce mot est déjà seul sur sa ligne ou si le mot et le signe ne tiendraient pas ensemble.
    // Symétriquement, un guillemet ouvrant ne finit pas une ligne : il emmène avec lui le mot qui le suit.
    std::vector<std::string> WrapParagraph(const std::string &text, int size) const
    {
        std::vector<std::string> lines;
        std::string line;
        size_t anchor = 0; // début, dans `line`, du dernier mot qui n'est pas un signe (0 : aucun mot avant lui)
        size_t position = StartOfWord(text, 0);
        while (position < text.size())
        {
            const size_t end = EndOfWord(text, position);
            std::string word = text.substr(position, end - position);
            position = end;

            if (IsOpeningGuillemet(word))
                JoinWithTheNextWord(text, size, word, position);

            if (!Fits(word, size))
            {
                if (!line.empty())
                    lines.push_back(line);
                while (!Fits(word, size))
                {
                    const size_t cut = LongestPrefixThatFits(word, size);
                    lines.push_back(word.substr(0, cut));
                    word = word.substr(cut);
                }
                line = word;
                anchor = 0;
            }
            else if (SignShouldTakeItsWordToTheNextLine(line, anchor, word, size))
            {
                lines.push_back(line.substr(0, anchor - 1));
                line = line.substr(anchor) + " " + word;
                anchor = 0;
            }
            else if (!line.empty() && !Fits(line + " " + word, size))
            {
                lines.push_back(line);
                line = word;
                anchor = 0;
            }
            else
            {
                if (!line.empty())
                    line += " ";
                if (!IsClosingPunctuation(word))
                    anchor = line.size();
                line += word;
            }
            position = StartOfWord(text, position);
        }
        if (!line.empty())
            lines.push_back(line);
        return lines;
    }

    // Un mot d'une partie (voir `Paragraphs`) commence au premier caractère qui n'est pas une espace et finit à l'espace suivante.
    static size_t StartOfWord(const std::string &text, size_t from)
    {
        while (from < text.size() && text[from] == ' ')
            ++from;
        return from;
    }

    static size_t EndOfWord(const std::string &text, size_t from)
    {
        const size_t space = text.find(' ', from);
        return space == std::string::npos ? text.size() : space;
    }

    static bool IsOpeningGuillemet(const std::string &word)
    {
        return word == "«";
    }

    // Le guillemet ouvrant, que le français sépare du mot suivant par une espace, ne finit pas une ligne : il forme
    // un seul mot avec le mot qu'il ouvre, sauf s'il n'y a pas de mot après lui ou si les deux ne tiendraient pas
    // ensemble sur une ligne (il garde alors la place d'un mot ordinaire).
    void JoinWithTheNextWord(const std::string &text, int size, std::string &word, size_t &position) const
    {
        const size_t start = StartOfWord(text, position);
        if (start == text.size())
            return;
        const size_t end = EndOfWord(text, start);
        const std::string joined = word + " " + text.substr(start, end - start);
        if (!Fits(joined, size))
            return;
        word = joined;
        position = end;
    }

    // Le signe ne tient plus sur la ligne, mais il tiendrait sur la suivante avec le mot (et les signes) qui le précèdent.
    // Quand ce mot est seul sur la ligne (`anchor` vaut 0), les deux mesures sont identiques : la condition est fausse.
    bool SignShouldTakeItsWordToTheNextLine(const std::string &line, size_t anchor, const std::string &word, int size) const
    {
        return IsClosingPunctuation(word) && !Fits(line + " " + word, size) &&
               Fits(line.substr(anchor) + " " + word, size);
    }

    // Un mot composé uniquement de signes que la typographie française sépare du mot précédent par une
    // espace (« Quoi ? », « 50 % », « 10 € », « Quoi ?! ») : il reste sur la ligne de ce mot.
    static bool IsClosingPunctuation(const std::string &word)
    {
        static const char *const signs[] = {"?", "!", ":", ";", "»", ")", "%", "€", "…"};
        size_t position = 0;
        while (position < word.size())
        {
            bool found = false;
            for (const char *sign : signs)
            {
                const size_t length = std::char_traits<char>::length(sign);
                if (word.compare(position, length, sign) == 0)
                {
                    position += length;
                    found = true;
                    break;
                }
            }
            if (!found)
                return false;
        }
        return !word.empty();
    }

    // Chaque mot de chaque partie (les mots que `WrapParagraph` place) tient sur une ligne : aucun n'est coupé à la lettre.
    bool EveryWordFits(const std::string &text, int size) const
    {
        for (const std::string &paragraph : Paragraphs(text))
        {
            size_t start = StartOfWord(paragraph, 0);
            while (start < paragraph.size())
            {
                const size_t end = EndOfWord(paragraph, start);
                if (!Fits(paragraph.substr(start, end - start), size))
                    return false;
                start = StartOfWord(paragraph, end);
            }
        }
        return true;
    }

    bool Fits(const std::string &text, int size) const
    {
        return measurer.Width(text, size) <= areaWidth;
    }

    size_t LongestPrefixThatFits(const std::string &word, int size) const
    {
        const size_t count = Utf8::CharacterCount(word);
        size_t best = 0;
        for (size_t characters = 1; characters <= count; ++characters)
        {
            const size_t offset = Utf8::ByteOffsetOfCharacter(word, characters);
            if (!Fits(word.substr(0, offset), size))
                break;
            best = offset;
        }
        return best == 0 ? Utf8::ByteOffsetOfCharacter(word, 1) : best;
    }
};

#endif
