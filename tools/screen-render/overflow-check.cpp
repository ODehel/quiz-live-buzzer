// Vérifie en pixels qu'un texte extrême du hub reste dans sa zone de contenu (US-FW-008 : « il ne sort pas de l'écran »), sur la dalle en mémoire de `MemoryPanel.h`.
// Les textes sont les bornes du hub : titre de 250 caractères, proposition et réponse de 40, nom de 40 ; en glyphes les plus larges (« W », « ¼ », « — »), d'un seul mot, en mots qui ne tiennent pas deux par ligne,
// ou en lignes d'une lettre. Pour chaque écran, on dessine le même écran avec un texte court, puis avec le texte extrême : tout pixel qui change doit tomber dans la zone prévue pour ce texte.
// Les cartes de proposition font exception : la pastille des quatre cartes change avec le texte le plus long, elles sont donc jugées sur leurs cadres (rien ne change entre les cartes, sous le bandeau).
// Un texte que la zone ne peut pas contenir est coupé par « … » (US-FW-008 CA-7) : aucun cas n'est exclu. Code de sortie 1 si une vérification échoue (chacune est nommée).
#include "ScreenChecks.h"
#include "PhotoDisplay.h" // `GfxScreen` l'implémente : sans cette ligne, le scanneur de PlatformIO ne trouve pas `lib/photo`
#include <algorithm>
#include "fonts/OswaldRegular30.h"
#include "fonts/OswaldRegular38.h"
#include "fonts/OswaldRegular48.h"
#include "GfxFontMetrics.h"
#include "ProportionalTextMeasurer.h"

using namespace ScreenChecks;

namespace
{
    // Les bornes du hub (US-005 du hub, lu dans US-FW-008) : ce que le buzzer doit tenir.
    constexpr int titleLimit = 250;
    constexpr int choiceLimit = 40; // proposition, réponse d'une question de rapidité, nom du joueur et nom du quiz

    std::string Repeat(const std::string &unit, int count)
    {
        std::string text;
        for (int i = 0; i < count; ++i)
            text += unit;
        return text;
    }

    // `total` caractères en mots de `wordLength` caractères séparés par une espace (la dernière espace comptée, jamais en fin de texte).
    std::string Words(const std::string &unit, int wordLength, int total)
    {
        std::string text;
        int count = 0;
        while (count < total)
        {
            if (count > 0)
            {
                text += ' ';
                if (++count >= total)
                    break;
            }
            const int length = std::min(wordLength, total - count);
            text += Repeat(unit, length);
            count += length;
        }
        return text;
    }

    // Un texte extrême : son nom et ses caractères ; il doit tenir dans la zone de contenu (coupé par « … » quand il ne tient pas).
    struct Extreme
    {
        std::string name;
        std::string text;
    };

    // Les écrans à titre : leurs noms servent à l'affichage des échecs.
    const std::string questionTitleScreen = "titre de question";
    const std::string speedOpeningScreen = "ouverture de rapidité";
    const std::string yourTurnScreen = "« À toi ! »";
    const std::string buzzedScreen = "« X a buzzé »";
    const std::string lostTitleScreen = "coupure sur un titre de rapidité";

    std::vector<Extreme> Titles()
    {
        return {
            {"250 « W » d'un seul mot", Repeat("W", titleLimit)},
            {"250 « ¼ » d'un seul mot", Repeat("¼", titleLimit)},
            {"« W » seuls séparés par des espaces", Words("W", 1, titleLimit)},
            {"mots de 9 « W »", Words("W", 9, titleLimit)},
            {"majuscules réalistes", "QUEL ÉCRIVAIN FRANÇAIS A PUBLIÉ EN 1862 UN ROMAN FLEUVE SUR LA MISÈRE ET LA RÉDEMPTION, ADAPTÉ DEPUIS AU THÉÂTRE, AU CINÉMA ET EN COMÉDIE MUSICALE, ET DONT LE HÉROS, UN ANCIEN FORÇAT NOMMÉ JEAN VALJEAN, POURSUIVI PAR L’INSPECTEUR JAVERT, TRAVERSE TOUTE UNE ÉPOQUE ?"},
            {"mots de 18 « W »", Words("W", 18, titleLimit)},
            {"mots de 14 « ¼ »", Words("¼", 14, titleLimit)},
            {"125 lignes d'une lettre", Repeat("W\n", titleLimit / 2)},
        };
    }

    std::vector<Extreme> Choices()
    {
        return {
            {"40 « W » d'un seul mot", Repeat("W", choiceLimit)},
            {"40 « ¼ » d'un seul mot", Repeat("¼", choiceLimit)},
            {"40 « — » d'un seul mot", Repeat("—", choiceLimit)},
            {"deux mots de 19 et 20 « W »", Repeat("W", 19) + " " + Repeat("W", 20)},
            {"mots de 4 « W »", Words("W", 4, choiceLimit)},
            {"« W » seuls séparés par des espaces", Words("W", 1, choiceLimit)},
        };
    }

    std::vector<Extreme> Names()
    {
        return {
            {"40 « W » d'un seul mot", Repeat("W", choiceLimit)},
            {"40 « ¼ » d'un seul mot", Repeat("¼", choiceLimit)},
            {"deux mots de 19 et 20 « W »", Repeat("W", 19) + " " + Repeat("W", 20)},
        };
    }

    Region Inset(const Region &region, int margin)
    {
        return {region.x + margin, region.y + margin, region.width - 2 * margin, region.height - 2 * margin};
    }

    Region Of(const ZoneRect &rect)
    {
        return {rect.x, rect.y, rect.width, rect.height};
    }

    const std::string shortText = "Oui";

    // La géométrie des zones, écrite en pixels comme la spec (US-FW-008, US-FW-012, US-FW-013, US-FW-015) : si une constante de production change, les zones jugées ici ne la suivent pas, et la preuve le dit.
    static_assert(TopBar::Height == 60 && HeaderBand::Height == 60 && HeaderBand::Bottom == 120, "le bandeau du haut et l'en-tête font 60 px chacun");
    static_assert(SpeedOpeningScreen::TitleZoneHeight == 280 && DimmedScreen::TitleZoneHeight == 280, "la zone du titre d'un écran de rapidité : 800 x 280 px sous l'en-tête");
    static_assert(StatusBannerScreen::BannerHeight == 60 && ConnectionLostScreen::DimmedTop == 120 && SpeedResultScreen::AnswerTop == 180, "le bandeau d'état, le haut de la zone atténuée et celui de la réponse");

    // Le seul endroit qui dit si un cas est jugé : on dessine le même écran court, puis extrême, et on compte les pixels qui changent hors de `allowed`.
    class Judge
    {
    private:
        Checks &checks;
        MemoryDevice &lcd;

        Pixels Render(const TopBar &topBar, const ScreenModel &model)
        {
            Scenario scenario(lcd);
            scenario.screen.Display(topBar, model);
            return Capture(lcd);
        }

    public:
        Judge(Checks &checks, MemoryDevice &lcd) : checks(checks), lcd(lcd)
        {
        }

        void Confined(const std::string &screenName, const Extreme &extreme, const TopBar &shortBar, const ScreenModel &shortModel, const TopBar &extremeBar, const ScreenModel &extremeModel,
                      const std::vector<Region> &allowed)
        {
            const std::string name = screenName + ", " + extreme.name;
            const Difference difference = Compare(Render(shortBar, shortModel), Render(extremeBar, extremeModel), lcd.width(), allowed);
            checks.Expect(difference.total > 0, name + " : le texte extrême est bien dessiné (l'écran diffère du texte court)");
            checks.Expect(difference.outside == 0, name + " : aucun pixel hors de la zone de contenu");
            if (difference.outside != 0)
                std::fprintf(stderr, "  %d px hors de la zone\n", difference.outside);
        }

        void Confined(const std::string &screenName, const Extreme &extreme, const TopBar &topBar, const ScreenModel &shortModel, const ScreenModel &extremeModel, const std::vector<Region> &allowed)
        {
            Confined(screenName, extreme, topBar, shortModel, topBar, extremeModel, allowed);
        }
    };

    ProportionalTextMeasurer MakeMeasurer()
    {
        return ProportionalTextMeasurer({ReadFontMetrics(OswaldRegular48, QuizLineSpacingPercent), ReadFontMetrics(OswaldRegular38, QuizLineSpacingPercent), ReadFontMetrics(OswaldRegular30, QuizLineSpacingPercent)});
    }

    const TopBar player = TopBar::ForPlayer("Léa");
    const TopBar coloredPlayer = TopBar::ForAccount("quiz_buzzer_02");

    // La coupure (bandeau « Connexion perdue · Reconnexion… ») sur le dernier écran atténué : le champ `field` de `DimmedScreen` prend `value`.
    template <typename Field, typename Value>
    ConnectionLostScreen LostOver(Field DimmedScreen::*field, const Value &value)
    {
        ConnectionLostScreen lost{"Connexion perdue", "Reconnexion…"};
        lost.dimmed.*field = value;
        return lost;
    }

    // --- Titres de 250 caractères : la zone de texte de l'écran, la marge de 10 px retirée de chaque bord (US-FW-008).
    void CheckTitles(Judge &judge, const MemoryDevice &lcd)
    {
        const int width = lcd.width();
        const Region belowTopBar = Inset({0, TopBar::Height, width, lcd.height() - TopBar::Height}, TextArea::Margin);
        const Region titleZone = Inset({0, HeaderBand::Bottom, width, SpeedOpeningScreen::TitleZoneHeight}, TextArea::Margin);
        const Region lostTitleZone = Inset({0, ConnectionLostScreen::DimmedTop, width, DimmedScreen::TitleZoneHeight}, TextArea::Margin);

        for (const Extreme &title : Titles())
        {
            judge.Confined(questionTitleScreen, title, player, QuestionTitleScreen{"Question 3", shortText}, QuestionTitleScreen{"Question 3", title.text}, {belowTopBar});
            judge.Confined(speedOpeningScreen, title, player, SpeedOpeningScreen{"Question 4", shortText, "Appuie sur le bouton rouge"},
                           SpeedOpeningScreen{"Question 4", title.text, "Appuie sur le bouton rouge"}, {titleZone});
            judge.Confined(yourTurnScreen, title, player, StatusBannerScreen{"", "À toi !", shortText, "Réponds à voix haute"}, StatusBannerScreen{"", "À toi !", title.text, "Réponds à voix haute"}, {titleZone});
            judge.Confined(buzzedScreen, title, player, StatusBannerScreen{"Jérôme", " a buzzé", shortText, ""}, StatusBannerScreen{"Jérôme", " a buzzé", title.text, ""}, {titleZone});

            judge.Confined(lostTitleScreen, title, player.WithLinkCut(), LostOver(&DimmedScreen::title, shortText), LostOver(&DimmedScreen::title, title.text), {lostTitleZone});
        }
    }

    // --- Propositions de 40 caractères : jugées sur les cadres des cartes (la pastille des quatre cartes suit le texte le plus long).
    std::vector<Region> CardFrames(const MemoryDevice &lcd, int areaTop)
    {
        const ZoneGrid grid(lcd.width(), areaTop, lcd.height() - areaTop);
        std::vector<Region> frames;
        for (size_t zone = 0; zone < ZoneGrid::ZoneCount; ++zone)
            frames.push_back(Of(grid.FrameAt(zone)));
        return frames;
    }

    std::vector<std::string> ChoicesWith(size_t position, const std::string &text)
    {
        std::vector<std::string> texts(ZoneGrid::ZoneCount, shortText);
        texts[position] = text;
        return texts;
    }

    void CheckChoices(Judge &judge, const MemoryDevice &lcd)
    {
        const std::vector<Region> frames = CardFrames(lcd, HeaderBand::Bottom);
        // La pilule déborde de `ChoiceTagOverhang` px au-dessus de la carte choisie : le texte extrême d'une autre carte (celle du dessus, pour une carte du bas) est dessous, il peut en changer la part recouverte.
        std::vector<Region> framesWithTag = frames;
        for (Region &frame : framesWithTag)
        {
            frame.y -= ZoneGrid::ChoiceTagOverhang;
            frame.height += ZoneGrid::ChoiceTagOverhang;
        }
        const std::vector<Region> lostFrames = CardFrames(lcd, ConnectionLostScreen::DimmedTop);
        const std::vector<std::string> shortChoices(ZoneGrid::ZoneCount, shortText);
        for (const Extreme &choice : Choices())
        {
            for (size_t position = 0; position < ZoneGrid::ZoneCount; ++position)
            {
                const std::string where = " (carte " + std::string(1, static_cast<char>('A' + position)) + ")";
                const std::vector<std::string> texts = ChoicesWith(position, choice.text);
                judge.Confined("propositions" + where, choice, player, ZonesScreen{shortChoices, "Question 3"}, ZonesScreen{texts, "Question 3"}, frames);
                // Le vote (US-FW-011 CA-10) : la carte choisie porte son cadre ; la pilule de son étiquette déborde de la carte, la différence est donc jugée sur les cadres élargis de la bande de la pilule.
                judge.Confined("proposition choisie" + where, choice, coloredPlayer, MarkedZonesScreen{"Réponse enregistrée", shortChoices, position, std::nullopt, "", true, coloredPlayer.playerColor},
                               MarkedZonesScreen{"Réponse enregistrée", texts, position, std::nullopt, "", true, coloredPlayer.playerColor}, framesWithTag);
                judge.Confined("coupure sur les propositions" + where, choice, player.WithLinkCut(), LostOver(&DimmedScreen::zoneTexts, shortChoices), LostOver(&DimmedScreen::zoneTexts, texts), lostFrames);
            }
            const std::vector<std::string> allExtreme(ZoneGrid::ZoneCount, choice.text);
            judge.Confined("propositions (quatre cartes)", choice, player, ZonesScreen{shortChoices, "Question 3"}, ZonesScreen{allExtreme, "Question 3"}, frames);
        }
    }

    // --- L'étiquette « Ton choix » à cheval sur le bord haut de la carte (US-FW-011 CA-10) : ce qu'elle recouvre. L'encre d'un texte sous la pilule est ce qui change entre l'écran et le même écran sans ce texte.
    // Les propositions vraisemblables (jusqu'aux 40 caractères du hub, en mots) n'y laissent aucun pixel d'encre ; l'en-tête, centré dans sa bande, y laisse le pied de ses lettres : borné, et dit en dette.
    // Un mot de 40 « W » (coupé par « … »), qui remplit la carte, n'est pas jugé : il est recouvert, comme n'importe quel texte qui remplit la carte jusqu'à son bord haut.
    constexpr int maxHeaderInkUnderTheTag = 90; // mesuré : 82 px sous l'en-tête « Bonne réponse : A · Votre réponse : A », sur la carte A (le pied de « Votre ») ; 36 px sous « Réponse enregistrée »

    int InkUnder(MemoryDevice &lcd, const Region &region, const ScreenModel &withText, const ScreenModel &withoutText)
    {
        Scenario with(lcd);
        with.screen.Display(coloredPlayer, withText);
        const Pixels drawn = Capture(lcd);
        Scenario without(lcd);
        without.screen.Display(coloredPlayer, withoutText);
        const Difference difference = Compare(drawn, Capture(lcd), lcd.width(), region);
        return difference.total - difference.outside;
    }

    void CheckChoiceTag(Checks &checks, MemoryDevice &lcd)
    {
        const ProportionalTextMeasurer measurer = MakeMeasurer();
        const ZoneGrid grid(lcd.width(), HeaderBand::Bottom, lcd.height() - HeaderBand::Bottom);
        const int labelWidth = measurer.Width(ChoiceMark::TagLabel, GfxFonts::Oswald30);
        const std::vector<std::string> noTexts(ZoneGrid::ZoneCount, "");
        const std::vector<std::vector<std::string>> propositions{
            {"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"},
            {"Le théorème de Pythagore énoncé", "La loi de la gravitation univ.", "Une phrase de vingt-huit lettres", "Un texte de quarante caractères au maximum ici"},
            {"Wolfgang Amadeus Mozart (1756)", "Ludwig van Beethoven (1770)", "Johann Sebastian Bach (1685)", "Frédéric Chopin (1810) pianiste"},
            {"Oui", "Non", "Peut-être", "Je ne sais pas"},
            {"Mots de quatre lettres mots de six", "Une très longue proposition de réponse qui", "Court", "Quarante caractères tout rond pour voir !!"}};
        std::vector<std::string> headers{"Question 3", "Question 12", "Réponse enregistrée", "Bonne réponse : A"};
        for (char correct = 'A'; correct <= 'D'; ++correct)
            for (char answered = 'A'; answered <= 'D'; ++answered)
                headers.push_back(std::string("Bonne réponse : ") + correct + " · Votre réponse : " + answered);
        for (size_t zone = 0; zone < ZoneGrid::ZoneCount; ++zone)
        {
            const ZoneRect tag = grid.ChoiceTagAt(zone, labelWidth);
            const Region region{tag.x, tag.y, tag.width, tag.height};
            const std::string where = " (carte " + std::string(1, static_cast<char>('A' + zone)) + ")";
            for (const std::vector<std::string> &texts : propositions)
                checks.Expect(InkUnder(lcd, region, ZonesScreen{texts, ""}, ZonesScreen{noTexts, ""}) == 0, "l'étiquette ne recouvre aucune encre de proposition (« " + texts[zone] + " »)" + where);
            for (const std::string &header : headers)
            {
                const int ink = InkUnder(lcd, region, ZonesScreen{noTexts, header}, ZonesScreen{noTexts, ""});
                checks.Expect(ink <= maxHeaderInkUnderTheTag, "l'étiquette ne recouvre que le pied de l'en-tête « " + header + " »" + where);
            }
        }
    }

    // --- Réponse de 40 caractères d'un résultat de rapidité : la bande sous le bandeau d'état, y comprise la place du libellé qui la suit.
    void CheckAnswers(Judge &judge, const MemoryDevice &lcd)
    {
        const int width = lcd.width();
        const Region answerBand = Inset({0, HeaderBand::Bottom, width, lcd.height() - HeaderBand::Bottom}, TextArea::Margin);
        const Region lostAnswerZone = Inset({0, SpeedResultScreen::AnswerTop, width, lcd.height() - SpeedResultScreen::AnswerTop}, TextArea::Margin);
        for (const Extreme &answer : Choices())
        {
            judge.Confined("résultat de rapidité", answer, player, SpeedResultScreen{"Question terminée", "Bonne réponse", shortText, SpeedVerdict::Over},
                           SpeedResultScreen{"Question terminée", "Bonne réponse", answer.text, SpeedVerdict::Over}, {answerBand});
            judge.Confined("coupure sur un résultat de rapidité", answer, player.WithLinkCut(), LostOver(&DimmedScreen::answer, shortText), LostOver(&DimmedScreen::answer, answer.text), {lostAnswerZone});
        }
    }

    // --- Noms de 40 caractères : le nom du joueur dans le bandeau du haut (sa colonne de gauche), dans le bandeau « X a buzzé », une ligne du classement (sa colonne du nom), une colonne du podium (sa boîte du nom).
    const std::vector<RankingRow> shortRows{{1, "Hélène", 120}, {2, "Jérôme", 90}, {3, "Maëlle", 70}};

    std::vector<RankingRow> RowsWith(size_t position, const std::string &name)
    {
        std::vector<RankingRow> rows = shortRows;
        rows[position].name = name;
        return rows;
    }

    // La colonne du nom d'une ligne du classement (US-FW-017 CA-9) : la ligne de 776 px moins 16 px de marge de chaque côté, le cercle de 34 px, 16 px d'écart de chaque côté et la colonne du score de 112 px.
    // Écrite en pixels, pas lue dans `RankingLayout::NameColumnWidth` que le dessin lit aussi.
    constexpr int rankingNameColumnWidth = 776 - 2 * 16 - 34 - 2 * 16 - 112;
    // Les lignes : la première à y 128, hauteur 76 px, 12 px entre deux lignes (quatre lignes jusqu'à y 468) ; le nom commence après la marge de la bande (12), celle de la ligne (16), le cercle (34) et l'écart (16).
    constexpr int rankingBandTop = 128;
    constexpr int rankingRowHeight = 76;
    constexpr int rankingRowGap = 12;
    constexpr int rankingNameLeft = 12 + 16 + 34 + 16;
    // La bande du podium (US-FW-018 CA-2) : de y 124 à y 380.
    constexpr int podiumBandTop = 124;
    constexpr int podiumBandBottom = 380;

    void CheckNames(Judge &judge, const MemoryDevice &lcd)
    {
        const ProportionalTextMeasurer measurer = MakeMeasurer();
        // Le nom reste à gauche de « Buzz’O’Live », centré : la zone s'arrête 10 px avant le bord gauche du titre (US-FW-009 CA-5) ; et non à `TopBarName::ColumnWidth`, que le dessin lit aussi.
        // US-FW-009 CA-5 : l'encre du nom reste à 10 px au moins de ce bord (écrit en pixels, pas lu dans `TopBarName::TitleGap`).
        constexpr int gapBeforeTheTitle = 10;
        const Region topBarName{0, 0, (lcd.width() - measurer.Width(TopBarName::Title, GfxFonts::Oswald30)) / 2 - gapBeforeTheTitle, TopBar::Height};
        // Avec la pastille (US-FW-009 CA-9) : la marge (10 px), la pastille (18 px) et son écart (12 px) avant le nom ; écrits en pixels, pas lus dans `TopBarName::NameLeft`.
        constexpr int nameLeftAfterDot = 10 + 18 + 12;
        const Region topBarNameAfterDot{nameLeftAfterDot, 0, topBarName.width - nameLeftAfterDot, TopBar::Height};
        const Region banner = Inset({0, TopBar::Height, lcd.width(), StatusBannerScreen::BannerHeight}, TextArea::Margin);
        // « X a buzzé » avec son temps (US-FW-012 CA-9, décision #246) : le chrono tient la droite du bandeau à partir de x 672 (l'anneau de 44 px, l'écart de 12 px et « 60 s » jusqu'à la marge de 10 px, en pixels de la spec) ;
        // le nom et « a buzzé » restent à sa gauche, dans les marges de 10 px.
        const Region bannerLeftOfTheCountdown = Inset({0, TopBar::Height, 672, StatusBannerScreen::BannerHeight}, TextArea::Margin);
        const WaitingScreen waiting{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock};
        const PodiumLayout podiumLayout(measurer, GfxFonts::Oswald30);
        const RankingScreen shortRanking{"Classement provisoire", shortRows, RankingRow{6, "Léa", 40}};

        for (const Extreme &name : Names())
        {
            judge.Confined("bandeau du haut", name, TopBar::ForPlayer(shortText), waiting, TopBar::ForPlayer(name.text), waiting, {topBarName});
            ConnectionLostScreen lost{"Connexion perdue", "Reconnexion…"};
            lost.dimmed.waiting = waiting;
            judge.Confined("bandeau du haut atténué", name, TopBar::ForPlayer(shortText).WithLinkCut(), lost, TopBar::ForPlayer(name.text).WithLinkCut(), lost, {topBarName});
            // US-FW-009 CA-9 : avec la pastille de la couleur du joueur (compte `quiz_buzzer_02`), le nom commence après elle et son écart et s'arrête toujours avant le titre.
            const TopBar shortColored = TopBar::ForPlayer(shortText).WithPlayerColor(Palette::PlayerColors[1]);
            const TopBar extremeColored = TopBar::ForPlayer(name.text).WithPlayerColor(Palette::PlayerColors[1]);
            judge.Confined("bandeau du haut avec pastille", name, shortColored, waiting, extremeColored, waiting, {topBarNameAfterDot});
            judge.Confined("bandeau du haut avec pastille, liaison coupée, sur l'écran de coupure", name, shortColored.WithLinkCut(), lost, extremeColored.WithLinkCut(), lost, {topBarNameAfterDot});
            judge.Confined(buzzedScreen + " (nom)", name, player, StatusBannerScreen{shortText, " a buzzé", shortText, ""}, StatusBannerScreen{name.text, " a buzzé", shortText, ""}, {banner});
            judge.Confined(buzzedScreen + " avec son temps (nom)", name, player, StatusBannerScreen{shortText, " a buzzé", shortText, "", Countdown{14, 30}}, StatusBannerScreen{name.text, " a buzzé", shortText, "", Countdown{14, 30}},
                           {bannerLeftOfTheCountdown});

            for (size_t position = 0; position <= shortRows.size(); ++position)
            {
                RankingScreen extremeRanking = shortRanking;
                if (position < shortRows.size())
                    extremeRanking.rows[position].name = name.text;
                else
                    extremeRanking.buzzerRow->name = name.text;
                const Region nameColumn{rankingNameLeft, rankingBandTop + static_cast<int>(position) * (rankingRowHeight + rankingRowGap), rankingNameColumnWidth, rankingRowHeight};
                const std::string where = " (ligne " + std::to_string(position + 1) + ")";
                judge.Confined("classement" + where, name, player, shortRanking, extremeRanking, {nameColumn});
                judge.Confined("coupure sur le classement" + where, name, player.WithLinkCut(), LostOver(&DimmedScreen::ranking, shortRanking), LostOver(&DimmedScreen::ranking, extremeRanking), {nameColumn});
            }

            const std::vector<PodiumColumn> columns = podiumLayout.Compute(shortRows);
            for (size_t position = 0; position < shortRows.size(); ++position)
            {
                const auto column = std::find_if(columns.begin(), columns.end(), [&](const PodiumColumn &candidate) { return candidate.name == shortRows[position].name; });
                const Region nameBox{column->x + TextArea::Margin, podiumBandTop, column->width - 2 * TextArea::Margin, podiumBandBottom - podiumBandTop};
                const std::vector<RankingRow> extremeRows = RowsWith(position, name.text);
                const std::string where = " (place " + std::to_string(position + 1) + ")";
                judge.Confined("podium" + where, name, player, PodiumScreen{"Classement final", shortRows}, PodiumScreen{"Classement final", extremeRows}, {nameBox});
                judge.Confined("coupure sur le podium" + where, name, player.WithLinkCut(), LostOver(&DimmedScreen::podium, shortRows), LostOver(&DimmedScreen::podium, extremeRows), {nameBox});
            }
        }
    }
}

int main()
{
    MemoryDevice lcd(BoardPanel.width, BoardPanel.height);
    lcd.init();
    Checks checks;
    Judge judge(checks, lcd);

    CheckTitles(judge, lcd);
    CheckChoices(judge, lcd);
    CheckChoiceTag(checks, lcd);
    CheckAnswers(judge, lcd);
    CheckNames(judge, lcd);

    return checks.Report();
}
