// Vérifie en pixels le redessin partiel du clignotement de `GfxScreen` (US-FW-016 CA-8, et le confinement et la phase de CA-9 ; les couleurs de CA-9 et la règle de l'animateur de CA-5 ne sont pas vues ici), sur la dalle en mémoire de `MemoryPanel.h`.
// Les images de référence (`references/`) ne couvrent que `Display` ; ici on prouve ce qu'elles ne disent pas : le redessin ne touche que sa région, change vraiment la phase,
// et revenir à la phase allumée redonne exactement l'écran complet. Code de sortie 1 si une vérification échoue (chacune est nommée).
#include "GfxScreen.h"
#include "MemoryPanel.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
    struct Region
    {
        int x;
        int y;
        int width;
        int height;

        bool Contains(int px, int py) const
        {
            return px >= x && px < x + width && py >= y && py < y + height;
        }
    };

    // L'état de la dalle : un pixel par case, dans l'ordre des lignes.
    using Pixels = std::vector<uint32_t>;

    struct Difference
    {
        int total = 0;   // pixels différents
        int outside = 0; // dont hors de la région attendue
    };

    class Checks
    {
    private:
        int failures = 0;
        int count = 0;

    public:
        void Expect(bool condition, const std::string &name)
        {
            ++count;
            if (!condition)
            {
                ++failures;
                std::fprintf(stderr, "ÉCHEC : %s\n", name.c_str());
            }
        }

        int Report() const
        {
            std::printf("%d vérifications, %d échec(s)\n", count, failures);
            return failures == 0 ? 0 : 1;
        }
    };

    Pixels Capture(MemoryDevice &lcd)
    {
        Pixels pixels;
        pixels.reserve(static_cast<size_t>(lcd.width()) * lcd.height());
        for (int y = 0; y < lcd.height(); ++y)
            for (int x = 0; x < lcd.width(); ++x)
                pixels.push_back(lcd.readPixel(x, y));
        return pixels;
    }

    Difference Compare(const Pixels &before, const Pixels &after, int width, const Region &expected)
    {
        Difference difference;
        for (size_t i = 0; i < before.size(); ++i)
        {
            if (before[i] == after[i])
                continue;
            ++difference.total;
            if (!expected.Contains(static_cast<int>(i % width), static_cast<int>(i / width)))
                ++difference.outside;
        }
        return difference;
    }

    // Un écran neuf par scénario : aucune police chargée ne passe d'un scénario à l'autre (comme `main.cpp`).
    struct Scenario
    {
        MemoryDevice &lcd;
        GfxScreen screen;

        explicit Scenario(MemoryDevice &device) : lcd(device), screen(device)
        {
        }

        ~Scenario()
        {
            lcd.unloadFont(); // `~VLWfont` appelle une méthode virtuelle pure si la dalle disparaît avant la police (constaté à -O0)
        }
    };

    const std::vector<std::string> choices{"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"};
    const std::string speedTitle = "Quel fleuve traverse Orléans, Tours et Nantes avant de rejoindre l’océan Atlantique ?";

    Region CellOf(const MemoryDevice &lcd, size_t zone)
    {
        const int areaTop = HeaderBand::Bottom;
        const ZoneRect cell = ZoneGrid(lcd.width(), areaTop, lcd.height() - areaTop).At(zone);
        return {cell.x, cell.y, cell.width, cell.height};
    }

    Region BannerOf(const MemoryDevice &lcd)
    {
        return {0, TopBar::Height, lcd.width(), HeaderBand::Height};
    }

    // Le redessin de la zone en évidence : `screenModel` affiché, puis la phase `Off`, puis `Lit`.
    void CheckZoneBlink(Checks &checks, MemoryDevice &lcd, const std::string &name, const MarkedZonesScreen &screenModel)
    {
        const TopBar topBar = TopBar::ForPlayer("Léa");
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

    for (size_t zone = 0; zone < choices.size(); ++zone)
        CheckZoneBlink(checks, lcd, "zone " + std::to_string(zone) + " choisie", MarkedZonesScreen{"Réponse enregistrée", choices, zone});
    CheckZoneBlink(checks, lcd, "bonne réponse A, réponse fausse B", MarkedZonesScreen{"Bonne réponse : A · Votre réponse : B", choices, 0, 1});
    CheckZoneRedrawWithoutHighlight(checks, lcd, "aucune zone en évidence", MarkedZonesScreen{"Question 3", choices});
    CheckZoneRedrawWithoutHighlight(checks, lcd, "zone en évidence sans texte", MarkedZonesScreen{"Question 3", {"Oui", "Non"}, 3});

    CheckBannerBlink(checks, lcd, "« À toi ! »", StatusBannerScreen{"", "À toi !", speedTitle, "Réponds à voix haute"}, true);
    CheckBannerBlink(checks, lcd, "« X a buzzé »", StatusBannerScreen{"Jérôme", " a buzzé", speedTitle, ""}, false);
    CheckBannerBlink(checks, lcd, "« Validé »", SpeedResultScreen{"Validé · +10 pts", "Bonne réponse", "La Loire", SpeedVerdict::Validated}, true);
    CheckBannerBlink(checks, lcd, "« Raté »", SpeedResultScreen{"Raté", "Bonne réponse", "La Loire", SpeedVerdict::Missed}, false);
    CheckBannerBlink(checks, lcd, "« Question terminée »", SpeedResultScreen{"Question terminée", "Bonne réponse", "La Loire", SpeedVerdict::Over}, false);

    return checks.Report();
}
