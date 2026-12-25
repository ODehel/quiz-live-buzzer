// Vérifie en pixels les redessins partiels de `GfxScreen` : le chrono de l'en-tête (US-FW-011 CA-15), le vote (US-FW-011 CA-12, avec `RetainingScreen`) et le clignotement (US-FW-016 CA-8, et le confinement et la phase de CA-9 ; les couleurs de CA-9 et la règle de l'animateur de CA-5 ne sont pas vues ici), sur la dalle en mémoire de `MemoryPanel.h`.
// Les images de référence (`references/`) ne couvrent que `Display` ; ici on prouve ce qu'elles ne disent pas : le redessin ne touche que sa région, change vraiment la phase,
// et revenir à la phase allumée redonne exactement l'écran complet. Code de sortie 1 si une vérification échoue (chacune est nommée).
// `GfxScreen.h` est inclus ici même si `ScreenChecks.h` l'inclut : le scanneur de dépendances de PlatformIO ne suit pas les en-têtes de `tools/` et ne trouverait pas les bibliothèques de `lib/`.
#include "GfxScreen.h"
#include "RetainingScreen.h"
#include "PhotoDisplay.h" // `GfxScreen` l'implémente : sans cette ligne, le scanneur de PlatformIO ne trouve pas `lib/photo`
#include "ScreenChecks.h"
#include <utility>

using namespace ScreenChecks;

namespace
{
    const std::vector<std::string> choices{"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"};
    const std::string speedTitle = "Quel fleuve traverse Orléans, Tours et Nantes avant de rejoindre l’océan Atlantique ?";

    // La région que le redessin de la zone peut changer : sa cellule, et la bande de `ChoiceTagOverhang` px au-dessus d'elle où l'étiquette « Ton choix » déborde (sur l'en-tête, ou sur la carte du dessus).
    Region CellOf(const MemoryDevice &lcd, size_t zone)
    {
        const int areaTop = HeaderBand::Bottom;
        const ZoneRect cell = ZoneGrid(lcd.width(), areaTop, lcd.height() - areaTop).At(zone);
        return {cell.x, cell.y - ZoneGrid::ChoiceTagOverhang, cell.width, cell.height + ZoneGrid::ChoiceTagOverhang};
    }

    // Les écrans du joueur `quiz_buzzer_02` : le vote (la zone choisie clignote, c'est le choix du joueur) et le résultat (la bonne réponse clignote, la zone du joueur est marquée).
    const TopBar secondAccount = TopBar::ForAccount("quiz_buzzer_02");
    const std::optional<uint32_t> colour2 = secondAccount.playerColor;

    MarkedZonesScreen Vote(size_t zone, const std::optional<Countdown> &countdown = std::nullopt)
    {
        return MarkedZonesScreen{"Réponse enregistrée", choices, zone, std::nullopt, "", true, colour2, countdown};
    }

    MarkedZonesScreen Result(size_t correct, std::optional<size_t> player)
    {
        return MarkedZonesScreen{"Bonne réponse : A · Votre réponse : B", choices, correct, player, "", false, colour2};
    }

    Region BannerOf(const MemoryDevice &lcd)
    {
        return {0, TopBar::Height, lcd.width(), HeaderBand::Height};
    }

    // Le redessin de la zone en évidence : `screenModel` affiché, puis la phase `Off`, puis `Lit`.
    void CheckZoneBlink(Checks &checks, MemoryDevice &lcd, const std::string &name, const MarkedZonesScreen &screenModel)
    {
        const TopBar topBar = secondAccount;
        const Region cell = CellOf(lcd, *screenModel.highlightedZone);
        Scenario scenario(lcd);
        scenario.screen.Display(topBar, screenModel);
        const Pixels displayed = Capture(lcd);

        scenario.screen.RedrawHighlightedZone(screenModel, BlinkPhase::Lit);
        checks.Expect(Compare(displayed, Capture(lcd), lcd.width(), cell).total == 0, name + " : la phase allumée redessinée ne change aucun pixel de l'écran affiché");

        scenario.screen.RedrawHighlightedZone(screenModel, BlinkPhase::Off);
        const Pixels off = Capture(lcd);
        const Difference toOff = Compare(displayed, off, lcd.width(), cell);
        checks.Expect(toOff.total > 0, name + " : la phase éteinte change la zone");
        checks.Expect(toOff.outside == 0, name + " : la phase éteinte ne change aucun pixel hors de la cellule de la zone");

        scenario.screen.RedrawHighlightedZone(screenModel, BlinkPhase::Off);
        checks.Expect(Compare(off, Capture(lcd), lcd.width(), cell).total == 0, name + " : redessiner deux fois la phase éteinte donne le même écran");

        scenario.screen.RedrawHighlightedZone(screenModel, BlinkPhase::Lit);
        checks.Expect(Compare(displayed, Capture(lcd), lcd.width(), cell).total == 0, name + " : le retour à la phase allumée redonne exactement l'écran affiché");
    }

    // La phase éteinte d'un vote est l'écran « comme si rien n'était choisi » (choix d'Olivier du 2026-12-19) : au pixel près l'écran des propositions sous le même en-tête, sans cadre, sans étiquette
    // et avec l'en-tête restitué sous la bande où l'étiquette débordait.
    void CheckVoteOffPhaseIsTheScreenWithNothingChosen(Checks &checks, MemoryDevice &lcd, size_t zone)
    {
        const std::string name = "zone " + std::to_string(zone) + " choisie";
        Scenario withChoice(lcd);
        withChoice.screen.Display(secondAccount, Vote(zone));
        withChoice.screen.RedrawHighlightedZone(Vote(zone), BlinkPhase::Off);
        const Pixels off = Capture(lcd);

        Scenario nothingChosen(lcd);
        nothingChosen.screen.Display(secondAccount, ZonesScreen{choices, "Réponse enregistrée"});
        const Pixels expected = Capture(lcd);

        checks.Expect(Compare(expected, off, lcd.width(), {0, 0, 0, 0}).total == 0, name + " : éteinte, l'écran est identique à celui où rien n'est choisi (étiquette et cadre effacés, en-tête restitué)");
    }

    // Ce qu'un changement de phase a le droit d'ÉCRIRE au vote (US-FW-016 CA-8, décision #248) : le cadre de 6 px (ses quatre bords, et ses quatre coins arrondis dans des carrés de 19 px, leur rayon)
    // et la place de l'étiquette « Ton choix ». Les tailles sont celles de la spec, non lues dans le code qui dessine.
    std::vector<Region> ChoiceMarkOf(const MemoryDevice &lcd, size_t zone)
    {
        constexpr int stroke = 6;
        constexpr int corner = 19;
        constexpr int tagLabelWidth = 102; // « Ton choix » en Oswald 30 px
        const ZoneGrid grid(lcd.width(), HeaderBand::Bottom, lcd.height() - HeaderBand::Bottom);
        const ZoneRect frame = grid.ChoiceFrameAt(zone);
        const ZoneRect tag = grid.ChoiceTagAt(zone, tagLabelWidth);
        const int right = frame.x + frame.width;
        const int bottom = frame.y + frame.height;
        return {{frame.x, frame.y, frame.width, stroke},
                {frame.x, bottom - stroke, frame.width, stroke},
                {frame.x, frame.y, stroke, frame.height},
                {right - stroke, frame.y, stroke, frame.height},
                {frame.x, frame.y, corner, corner},
                {right - corner, frame.y, corner, corner},
                {frame.x, bottom - corner, corner, corner},
                {right - corner, bottom - corner, corner, corner},
                {tag.x, tag.y, tag.width, tag.height}};
    }

    // La dalle de test compte chaque écriture, une fois par pixel, par tous les chemins de LovyanGFX : un chemin oublié rendrait les vérifications d'écriture vertes pour rien.
    void CheckThePanelCountsEveryWrite(Checks &checks, MemoryDevice &lcd)
    {
        constexpr Region block{10, 20, 4, 3};
        const std::vector<lgfx::rgb565_t> image(block.width * block.height);
        const std::vector<lgfx::argb8888_t> translucentImage(block.width * block.height, lgfx::argb8888_t(128, 255, 255, 255));
        const auto expectBlockCounted = [&](const std::string &path)
        {
            const Pixels counts = lcd.TakeWriteCounts();
            bool exact = true;
            for (size_t i = 0; i < counts.size(); ++i)
                exact = exact && counts[i] == (block.Contains(static_cast<int>(i % lcd.width()), static_cast<int>(i / lcd.width())) ? 1u : 0u);
            checks.Expect(exact, "dalle de test : " + path + " compté une fois par pixel");
        };
        lcd.TakeWriteCounts();
        for (int y = block.y; y < block.y + block.height; ++y)
            for (int x = block.x; x < block.x + block.width; ++x)
                lcd.drawPixel(x, y, Palette::White);
        expectBlockCounted("le pixel seul");
        lcd.fillRect(block.x, block.y, block.width, block.height, Palette::White);
        expectBlockCounted("l'aplat");
        lcd.setAddrWindow(block.x, block.y, block.width, block.height);
        lcd.pushBlock(Palette::White, block.width * block.height);
        expectBlockCounted("l'aplat dans une fenêtre");
        lcd.pushImage(block.x, block.y, block.width, block.height, image.data());
        expectBlockCounted("l'image");
        lcd.pushAlphaImage(block.x, block.y, block.width, block.height, translucentImage.data());
        expectBlockCounted("l'image translucide");
        lcd.setAddrWindow(block.x, block.y, block.width, block.height);
        lcd.pushPixels(image.data(), block.width * block.height);
        expectBlockCounted("la suite de pixels");
        lcd.copyRect(block.x, block.y, block.width, block.height, 100, 100);
        expectBlockCounted("la copie");
    }

    // Au vote, l'intérieur de la carte, sa pastille, l'en-tête, le chrono et les voisines ne sont pas réécrits hors du cadre et de la place de l'étiquette, même de leur propre couleur : `CheckZoneBlink` ne le verrait pas.
    void CheckVoteBlinkWritesOnlyTheMark(Checks &checks, MemoryDevice &lcd, const std::string &name, const MarkedZonesScreen &vote)
    {
        const std::vector<Region> mark = ChoiceMarkOf(lcd, *vote.highlightedZone);
        const Pixels nothingWritten(static_cast<size_t>(lcd.width()) * lcd.height());
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, vote);
        for (BlinkPhase phase : {BlinkPhase::Off, BlinkPhase::Lit})
        {
            const std::string step = name + (phase == BlinkPhase::Off ? " (éteint)" : " (allumé)");
            const Pixels before = Capture(lcd);
            lcd.TakeWriteCounts();
            scenario.screen.RedrawHighlightedZone(vote, phase);
            const Pixels written = lcd.TakeWriteCounts();
            const Pixels after = Capture(lcd);

            int unrecorded = 0;
            for (size_t i = 0; i < before.size(); ++i)
                unrecorded += before[i] != after[i] && written[i] == 0;
            checks.Expect(unrecorded == 0, step + " : la dalle a compté l'écriture de chaque pixel changé");
            const int outside = Compare(nothingWritten, written, lcd.width(), mark).outside;
            checks.Expect(outside == 0, step + " : " + std::to_string(outside) + " pixels écrits hors du cadre et de la place de l'étiquette");
        }
    }

    // La région du chrono (US-FW-011 CA-15), en pixels de la spec et non lue dans le code qui dessine : l'anneau de 44 px centré en y 90, un écart de 12 px et la largeur de « 60 s » jusqu'à la marge de droite (x 790).
    constexpr Region countdownRegion{672, 68, 118, 45};

    ZonesScreen Question(const std::optional<Countdown> &countdown)
    {
        return ZonesScreen{choices, "Question 3", countdown};
    }

    Pixels PixelsOf(MemoryDevice &lcd, const ScreenModel &screenModel)
    {
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, screenModel);
        return Capture(lcd);
    }

    // L'écran complet montre le chrono dans sa région et nulle part ailleurs, à chaque valeur du hub (0 à 60 s).
    void CheckCountdownStaysInItsRegion(Checks &checks, MemoryDevice &lcd)
    {
        const Pixels without = PixelsOf(lcd, Question(std::nullopt));
        for (int seconds = 0; seconds <= 60; ++seconds)
        {
            const Difference countdown = Compare(without, PixelsOf(lcd, Question(Countdown{seconds, 60})), lcd.width(), countdownRegion);
            checks.Expect(countdown.total > 0, "chrono à " + std::to_string(seconds) + " s : dessiné");
            checks.Expect(countdown.outside == 0, "chrono à " + std::to_string(seconds) + " s : aucun pixel hors de sa région");
        }
    }

    // De la seconde `before` à la seconde `after` : le seul redessin du chrono donne l'écran complet de la nouvelle valeur, sans toucher un pixel hors de sa région.
    void CheckCountdownRedraw(Checks &checks, MemoryDevice &lcd, int before, int after)
    {
        const std::string name = "chrono de " + std::to_string(before) + " à " + std::to_string(after) + " s";
        const Pixels expected = PixelsOf(lcd, Question(Countdown{after, 30}));
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, Question(Countdown{before, 30}));
        const Pixels displayed = Capture(lcd);

        scenario.screen.RedrawCountdown(Question(Countdown{after, 30}));

        const Pixels redrawn = Capture(lcd);
        checks.Expect(Compare(displayed, redrawn, lcd.width(), countdownRegion).outside == 0, name + " : aucun pixel ne change hors de la région");
        checks.Expect(Compare(expected, redrawn, lcd.width(), countdownRegion).total == 0, name + " : redessiné, l'écran est identique à l'écran complet");
    }

    // Le chrono de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-3) : la même région que celui des propositions, sur l'en-tête de la rapidité. Les mêmes preuves : dessiné et confiné à tout instant,
    // son seul redessin donne l'écran complet de la nouvelle seconde sans toucher un pixel hors de sa région (ni « Question N », ni le trait du bas, ni le titre, ni le pied).
    SpeedOpeningScreen Opening(const std::optional<Countdown> &countdown)
    {
        return SpeedOpeningScreen{"Question 4", speedTitle, "Appuie sur le bouton rouge", countdown};
    }

    void CheckSpeedCountdownStaysInItsRegion(Checks &checks, MemoryDevice &lcd)
    {
        const Pixels without = PixelsOf(lcd, Opening(std::nullopt));
        for (int seconds = 0; seconds <= 60; ++seconds)
        {
            const Difference countdown = Compare(without, PixelsOf(lcd, Opening(Countdown{seconds, 60})), lcd.width(), countdownRegion);
            checks.Expect(countdown.total > 0, "ouverture, chrono à " + std::to_string(seconds) + " s : dessiné");
            checks.Expect(countdown.outside == 0, "ouverture, chrono à " + std::to_string(seconds) + " s : aucun pixel hors de sa région");
        }
    }

    void CheckSpeedCountdownRedraw(Checks &checks, MemoryDevice &lcd, int before, int after)
    {
        const std::string name = "ouverture, chrono de " + std::to_string(before) + " à " + std::to_string(after) + " s";
        const Pixels expected = PixelsOf(lcd, Opening(Countdown{after, 30}));
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, Opening(Countdown{before, 30}));
        const Pixels displayed = Capture(lcd);

        scenario.screen.RedrawCountdown(Opening(Countdown{after, 30}));

        const Pixels redrawn = Capture(lcd);
        checks.Expect(Compare(displayed, redrawn, lcd.width(), countdownRegion).outside == 0, name + " : aucun pixel ne change hors de la région");
        checks.Expect(Compare(expected, redrawn, lcd.width(), countdownRegion).total == 0, name + " : redessiné, l'écran est identique à l'écran complet");
    }

    void CheckSpeedCountdownRedrawWithoutCountdown(Checks &checks, MemoryDevice &lcd)
    {
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, Opening(std::nullopt));
        const Pixels opening = Capture(lcd);
        scenario.screen.RedrawCountdown(Opening(std::nullopt));
        checks.Expect(Compare(opening, Capture(lcd), lcd.width(), {0, 0, 0, 0}).total == 0, "ouverture sans chrono : aucun pixel ne change");
    }

    // Après la réponse, le chrono et la carte choisie sont redessinés chacun à son tour, et leurs régions se touchent quand la carte est la B (choix d'Olivier du 2026-12-21, planche C) : l'étiquette allumée passe devant
    // le chrono, l'étiquette éteinte en rend le bas. À chaque étape, l'écran est au pixel près l'écran complet de la seconde et de la phase courantes : aucun chrono périmé, aucune étiquette effacée.
    void CheckCountdownAndBlink(Checks &checks, MemoryDevice &lcd, size_t zone)
    {
        const std::string name = "zone " + std::to_string(zone) + " choisie avec chrono";
        const auto lit = [&](int seconds) { return PixelsOf(lcd, Vote(zone, Countdown{seconds, 30})); };
        const auto off = [&](int seconds) { return PixelsOf(lcd, ZonesScreen{choices, "Réponse enregistrée", Countdown{seconds, 30}}); };
        const Pixels lit7 = lit(7), off7 = off(7), off6 = off(6), lit6 = lit(6), lit5 = lit(5), off4 = off(4);
        Scenario scenario(lcd);
        const auto expect = [&](const Pixels &expected, const std::string &step)
        { checks.Expect(Compare(expected, Capture(lcd), lcd.width(), {0, 0, 0, 0}).total == 0, name + " : " + step); };

        scenario.screen.Display(secondAccount, Vote(zone, Countdown{8, 30}));
        scenario.screen.RedrawCountdown(Vote(zone, Countdown{7, 30}), BlinkPhase::Lit);
        expect(lit7, "le chrono redessiné, étiquette allumée");
        scenario.screen.RedrawHighlightedZone(Vote(zone, Countdown{7, 30}), BlinkPhase::Off);
        expect(off7, "la phase éteinte garde le chrono à sa valeur courante");
        scenario.screen.RedrawCountdown(Vote(zone, Countdown{6, 30}), BlinkPhase::Off);
        expect(off6, "le chrono redessiné, étiquette éteinte");
        scenario.screen.RedrawHighlightedZone(Vote(zone, Countdown{6, 30}), BlinkPhase::Lit);
        expect(lit6, "la phase allumée repasse devant le chrono à sa valeur courante");
        scenario.screen.RedrawCountdown(Vote(zone, Countdown{5, 30}), BlinkPhase::Lit);
        expect(lit5, "le chrono passe en rose sous l'étiquette allumée");
        // La seconde et la phase changent au même tour : l'ordre de l'animateur (`RetainingScreen::Animate`), chrono puis zone, chacun avec les valeurs du tour.
        scenario.screen.RedrawCountdown(Vote(zone, Countdown{4, 30}), BlinkPhase::Off);
        scenario.screen.RedrawHighlightedZone(Vote(zone, Countdown{4, 30}), BlinkPhase::Off);
        expect(off4, "la seconde et la phase qui changent ensemble");
    }

    // Le redessin du chrono ne dessine l'étiquette « Ton choix » que si elle est dans sa région (carte B, phase allumée). Sous découpe, une étiquette dessinée pour rien n'écrit aucun pixel : la preuve est indirecte,
    // c'est la police restée chargée. Le chrono finit en 38 px ; le libellé de l'étiquette charge les 30 px.
    void CheckCountdownDrawsTheTagOnlyInItsRegion(Checks &checks, MemoryDevice &lcd, size_t zone)
    {
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, Question(Countdown{12, 30}));
        scenario.screen.RedrawCountdown(Question(Countdown{11, 30}));
        const int countdownFontHeight = lcd.fontHeight();
        scenario.screen.Display(secondAccount, Vote(zone, Countdown{12, 30}));

        scenario.screen.RedrawCountdown(Vote(zone, Countdown{11, 30}), BlinkPhase::Lit);

        const bool tagDrawn = lcd.fontHeight() != countdownFontHeight;
        const bool tagInRegion = zone == 1;
        checks.Expect(tagDrawn == tagInRegion, "zone " + std::to_string(zone) + " choisie : le redessin du chrono " + (tagInRegion ? "dessine l'étiquette, qui est dans sa région" : "ne dessine pas l'étiquette, hors de sa région"));
    }

    // Un écran sans chrono : son redessin ne peint rien, à aucune phase.
    void CheckCountdownRedrawWithoutCountdown(Checks &checks, MemoryDevice &lcd)
    {
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, Question(std::nullopt));
        const Pixels question = Capture(lcd);
        scenario.screen.RedrawCountdown(Question(std::nullopt));
        checks.Expect(Compare(question, Capture(lcd), lcd.width(), {0, 0, 0, 0}).total == 0, "question sans chrono : aucun pixel ne change");
        scenario.screen.Display(secondAccount, Vote(1));
        const Pixels vote = Capture(lcd);
        scenario.screen.RedrawCountdown(Vote(1), BlinkPhase::Off);
        checks.Expect(Compare(vote, Capture(lcd), lcd.width(), {0, 0, 0, 0}).total == 0, "vote sans chrono : aucun pixel ne change");
    }

    // La partie de l'en-tête que l'accusé a le droit d'écrire (US-FW-011 CA-12, décision #252), en pixels de la spec : ce qui est à gauche du chrono (x 672), ou toute la largeur s'il n'y en a pas.
    Region HeaderTextRegion(const MemoryDevice &lcd, const std::optional<Countdown> &countdown)
    {
        return {0, 60, countdown ? countdownRegion.x : lcd.width(), 60};
    }

    // Une question, son appui et son accusé, tels que `RetainingScreen` les donne à `GfxScreen` : la décision et le dessin sont prouvés ensemble.
    class VoteScenario
    {
    private:
        static constexpr unsigned long start = 1000;

        Checks &checks;
        MemoryDevice &lcd;
        std::string name;
        TopBar topBar;
        Scenario scenario;
        RetainingScreen retaining{scenario.screen, scenario.screen};

    public:
        VoteScenario(Checks &checks, MemoryDevice &lcd, const std::string &name, const TopBar &topBar, const ZonesScreen &question)
            : checks(checks), lcd(lcd), name(name), topBar(topBar), scenario(lcd)
        {
            retaining.Display(topBar, question);
            retaining.Animate(start);
        }

        void ShowOffPhase()
        {
            retaining.Animate(start);
            retaining.Animate(start + 500);
        }

        // `screenModel` affiché : l'écran est au pixel près l'écran complet, et rien n'est écrit hors de `allowed`, même de sa propre couleur.
        void Expect(const std::string &step, const MarkedZonesScreen &screenModel, const std::vector<Region> &allowed)
        {
            lcd.TakeWriteCounts();
            retaining.Display(topBar, screenModel);
            const Pixels written = lcd.TakeWriteCounts();
            const Pixels redrawn = Capture(lcd);
            const Pixels nothingWritten(written.size());
            const int outside = Compare(nothingWritten, written, lcd.width(), allowed).outside;
            checks.Expect(outside == 0, name + ", " + step + " : " + std::to_string(outside) + " pixels écrits hors de ce qui change");

            MarkedZonesScreen whole = std::get<MarkedZonesScreen>(retaining.LastScreen());
            whole.redraw = MarkedZonesRedraw::WholeScreen;
            MemoryDevice wholeLcd(lcd.width(), lcd.height());
            wholeLcd.init();
            Scenario wholeScenario(wholeLcd);
            wholeScenario.screen.Display(topBar, whole);
            checks.Expect(Compare(Capture(wholeLcd), redrawn, lcd.width(), {0, 0, 0, 0}).total == 0, name + ", " + step + " : l'écran est identique à l'écran complet");
        }
    };

    // Au vote, l'écran ne passe plus par le noir (US-FW-011 CA-12, US-FW-016 CA-8, décision #252) : l'appui n'écrit que la marque du choix, l'accusé la marque et l'en-tête à gauche du chrono,
    // que la marque soit allumée ou éteinte quand il arrive ; sans appui, l'accusé n'écrit que l'en-tête.
    void CheckVoteRedraw(Checks &checks, MemoryDevice &lcd, const std::string &name, const TopBar &topBar, const ZonesScreen &question, size_t zone)
    {
        const MarkedZonesScreen tap{"", {}, zone, std::nullopt, "", true};
        const MarkedZonesScreen acknowledgment{"Réponse enregistrée"};
        const Region header = HeaderTextRegion(lcd, question.countdown);
        const std::vector<Region> mark = ChoiceMarkOf(lcd, zone);
        std::vector<Region> markAndHeader = mark;
        markAndHeader.push_back(header);
        {
            VoteScenario vote(checks, lcd, name, topBar, question);
            vote.Expect("appui", tap, mark);
            vote.Expect("accusé, étiquette allumée", acknowledgment, markAndHeader);
            vote.ShowOffPhase();
            vote.Expect("accusé répété, étiquette éteinte", acknowledgment, mark);
        }
        {
            VoteScenario vote(checks, lcd, name, topBar, question);
            vote.Expect("appui", tap, mark);
            vote.ShowOffPhase();
            vote.Expect("accusé, étiquette éteinte", acknowledgment, markAndHeader);
        }
        VoteScenario vote(checks, lcd, name, topBar, question);
        vote.Expect("accusé sans appui", acknowledgment, {header});
    }

    // Aucune zone en évidence, ou une zone absente du texte : rien n'est repeint, à aucune phase.
    void CheckZoneRedrawWithoutHighlight(Checks &checks, MemoryDevice &lcd, const std::string &name, const MarkedZonesScreen &screenModel)
    {
        Scenario scenario(lcd);
        scenario.screen.Display(TopBar::ForPlayer("Léa"), screenModel);
        const Pixels displayed = Capture(lcd);
        for (BlinkPhase phase : {BlinkPhase::Off, BlinkPhase::Lit})
        {
            scenario.screen.RedrawHighlightedZone(screenModel, phase);
            checks.Expect(Compare(displayed, Capture(lcd), lcd.width(), {0, 0, 0, 0}).total == 0,
                          name + (phase == BlinkPhase::Off ? " (éteint)" : " (allumé)") + " : aucun pixel ne change");
        }
    }

    template <typename Banner>
    void CheckBannerBlink(Checks &checks, MemoryDevice &lcd, const std::string &name, const Banner &screenModel, bool blinks)
    {
        const Region band = BannerOf(lcd);
        Scenario scenario(lcd);
        scenario.screen.Display(TopBar::ForPlayer("Léa"), screenModel);
        const Pixels displayed = Capture(lcd);

        scenario.screen.RedrawBanner(screenModel, BlinkPhase::Lit);
        checks.Expect(Compare(displayed, Capture(lcd), lcd.width(), band).total == 0, name + " : la phase allumée redessinée ne change aucun pixel de l'écran affiché");

        scenario.screen.RedrawBanner(screenModel, BlinkPhase::Off);
        const Difference toOff = Compare(displayed, Capture(lcd), lcd.width(), band);
        checks.Expect(toOff.outside == 0, name + " : la phase éteinte ne change aucun pixel hors du bandeau de 800 × 60 px");
        if (blinks)
            checks.Expect(toOff.total > 0, name + " : la phase éteinte change le bandeau");
        else
            checks.Expect(toOff.total == 0, name + " : le bandeau ne clignote pas (US-FW-016 CA-5), aucun pixel ne change");

        scenario.screen.RedrawBanner(screenModel, BlinkPhase::Lit);
        checks.Expect(Compare(displayed, Capture(lcd), lcd.width(), band).total == 0, name + " : le retour à la phase allumée redonne exactement l'écran affiché");
    }
}

int main()
{
    MemoryDevice lcd(BoardPanel.width, BoardPanel.height);
    lcd.init();
    Checks checks;

    CheckThePanelCountsEveryWrite(checks, lcd);
    for (size_t zone = 0; zone < choices.size(); ++zone)
    {
        CheckZoneBlink(checks, lcd, "zone " + std::to_string(zone) + " choisie", Vote(zone));
        CheckVoteOffPhaseIsTheScreenWithNothingChosen(checks, lcd, zone);
        CheckVoteBlinkWritesOnlyTheMark(checks, lcd, "zone " + std::to_string(zone) + " choisie", Vote(zone));
    }
    CheckCountdownStaysInItsRegion(checks, lcd);
    for (const auto &[before, after] : std::vector<std::pair<int, int>>{{30, 29}, {10, 9}, {6, 5}, {1, 0}, {23, 15}, {4, 25}})
        CheckCountdownRedraw(checks, lcd, before, after);
    for (size_t zone = 0; zone < choices.size(); ++zone)
    {
        CheckZoneBlink(checks, lcd, "zone " + std::to_string(zone) + " choisie avec chrono", Vote(zone, Countdown{12, 30}));
        CheckCountdownAndBlink(checks, lcd, zone);
        CheckCountdownDrawsTheTagOnlyInItsRegion(checks, lcd, zone);
        CheckVoteBlinkWritesOnlyTheMark(checks, lcd, "zone " + std::to_string(zone) + " choisie avec chrono", Vote(zone, Countdown{12, 30}));
    }
    CheckCountdownRedrawWithoutCountdown(checks, lcd);
    CheckSpeedCountdownStaysInItsRegion(checks, lcd);
    for (const auto &[before, after] : std::vector<std::pair<int, int>>{{30, 29}, {10, 9}, {6, 5}, {1, 0}, {23, 15}, {4, 25}})
        CheckSpeedCountdownRedraw(checks, lcd, before, after);
    CheckSpeedCountdownRedrawWithoutCountdown(checks, lcd);
    // Les votes aux contenus limites : moins de quatre cartes, des textes qui remplissent la leur, un compte sans couleur de joueur.
    const std::string longText(40, 'W');
    for (const auto &[name, vote] : std::vector<std::pair<std::string, MarkedZonesScreen>>{
             {"vote à deux propositions", {"Réponse enregistrée", {"Oui", "Non"}, 1, std::nullopt, "", true, colour2, Countdown{12, 30}}},
             {"vote aux textes longs", {"Réponse enregistrée", {longText, longText, longText, longText}, 2, std::nullopt, "", true, colour2, Countdown{12, 30}}},
             {"vote sans couleur de joueur", {"Réponse enregistrée", choices, 3, std::nullopt, "", true, std::nullopt, Countdown{12, 30}}}})
    {
        CheckZoneBlink(checks, lcd, name, vote);
        CheckVoteBlinkWritesOnlyTheMark(checks, lcd, name, vote);
    }

    // L'appui puis l'accusé, de l'écran de la question à celui de la réponse : les quatre cartes, avec et sans chrono, puis les contenus limites.
    for (size_t zone = 0; zone < choices.size(); ++zone)
    {
        CheckVoteRedraw(checks, lcd, "vote " + std::to_string(zone), secondAccount, Question(std::nullopt), zone);
        CheckVoteRedraw(checks, lcd, "vote " + std::to_string(zone) + " avec chrono", secondAccount, Question(Countdown{12, 30}), zone);
    }
    CheckVoteRedraw(checks, lcd, "vote à deux propositions, chrono rose", secondAccount, ZonesScreen{{"Oui", "Non"}, "Question 3", Countdown{4, 30}}, 1);
    CheckVoteRedraw(checks, lcd, "vote aux textes longs", secondAccount, ZonesScreen{{longText, longText, longText, longText}, "Question 3", Countdown{12, 30}}, 2);
    CheckVoteRedraw(checks, lcd, "vote sans couleur de joueur", TopBar::ForPlayer("Léa"), Question(Countdown{12, 30}), 3);

    // Le résultat : la bonne réponse clignote, la zone du joueur (fausse ou juste, voisine au-dessus, en dessous ou à côté) garde son cadre et son étiquette, dont la pilule déborde dans la région redessinée.
    for (size_t correct = 0; correct < choices.size(); ++correct)
        for (size_t player = 0; player < choices.size(); ++player)
            CheckZoneBlink(checks, lcd, "bonne réponse " + std::string(1, static_cast<char>('A' + correct)) + ", joueur " + std::string(1, static_cast<char>('A' + player)), Result(correct, player));
    CheckZoneBlink(checks, lcd, "bonne réponse A, joueur sans réponse", Result(0, std::nullopt));
    CheckZoneRedrawWithoutHighlight(checks, lcd, "aucune zone en évidence", MarkedZonesScreen{"Question 3", choices});
    CheckZoneRedrawWithoutHighlight(checks, lcd, "zone en évidence sans texte", MarkedZonesScreen{"Question 3", {"Oui", "Non"}, 3});

    CheckBannerBlink(checks, lcd, "« À toi ! »", StatusBannerScreen{"", "À toi !", speedTitle, "Réponds à voix haute"}, true);
    CheckBannerBlink(checks, lcd, "« X a buzzé »", StatusBannerScreen{"Jérôme", " a buzzé", speedTitle, ""}, false);
    CheckBannerBlink(checks, lcd, "« Validé »", SpeedResultScreen{"Validé · +10 pts", "Bonne réponse", "La Loire", SpeedVerdict::Validated}, true);
    CheckBannerBlink(checks, lcd, "« Raté »", SpeedResultScreen{"Raté", "Bonne réponse", "La Loire", SpeedVerdict::Missed}, false);
    CheckBannerBlink(checks, lcd, "« Question terminée »", SpeedResultScreen{"Question terminée", "Bonne réponse", "La Loire", SpeedVerdict::Over}, false);

    return checks.Report();
}
