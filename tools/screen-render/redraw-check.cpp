// Vérifie en pixels le redessin partiel du clignotement de `GfxScreen` (US-FW-016 CA-8, et le confinement et la phase de CA-9 ; les couleurs de CA-9 et la règle de l'animateur de CA-5 ne sont pas vues ici), sur la dalle en mémoire de `MemoryPanel.h`.
// Les images de référence (`references/`) ne couvrent que `Display` ; ici on prouve ce qu'elles ne disent pas : le redessin ne touche que sa région, change vraiment la phase,
// et revenir à la phase allumée redonne exactement l'écran complet. Code de sortie 1 si une vérification échoue (chacune est nommée).
// `GfxScreen.h` est inclus ici même si `ScreenChecks.h` l'inclut : le scanneur de dépendances de PlatformIO ne suit pas les en-têtes de `tools/` et ne trouverait pas les bibliothèques de `lib/`.
#include "GfxScreen.h"
#include "ScreenChecks.h"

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

    MarkedZonesScreen Vote(size_t zone)
    {
        return MarkedZonesScreen{"Réponse enregistrée", choices, zone, std::nullopt, "", true, colour2};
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

    // La dalle réelle affiche son tampon d'image en continu : tout état intermédiaire écrit dans ce tampon est vu (le « voile noir » du smoke de #305 : le fond violet repeint avant la carte).
    // Le redessin d'une phase à l'autre ne doit donc montrer, sur la carte de la zone, que la phase d'avant puis la phase d'après : après chaque écriture dans la dalle, chacun des cinq points
    // de l'intérieur de la carte vaut sa couleur d'avant ou sa couleur d'après, jamais une troisième (fond nu, noir ou autre).
    void CheckZoneBlinkShowsNothingBetweenThePhases(Checks &checks, MemoryDevice &lcd, const std::string &name, const MarkedZonesScreen &screenModel)
    {
        Scenario scenario(lcd);
        scenario.screen.Display(secondAccount, screenModel);

        const ZoneRect card = ZoneGrid(lcd.width(), HeaderBand::Bottom, lcd.height() - HeaderBand::Bottom).FrameAt(*screenModel.highlightedZone);
        const int probes[][2] = {{card.x + card.width / 2, card.y + card.height / 2},
                                 {card.x + 40, card.y + 40},
                                 {card.x + card.width - 40, card.y + 40},
                                 {card.x + 40, card.y + card.height - 40},
                                 {card.x + card.width - 40, card.y + card.height - 40}};
        const auto read = [&]
        {
            std::vector<uint32_t> values;
            for (const auto &probe : probes)
                values.push_back(lcd.readPixel(probe[0], probe[1]));
            return values;
        };

        std::vector<uint32_t> lit = read();
        scenario.screen.RedrawHighlightedZone(screenModel, BlinkPhase::Off);
        const std::vector<uint32_t> off = read();
        scenario.screen.RedrawHighlightedZone(screenModel, BlinkPhase::Lit);

        struct Transition
        {
            BlinkPhase to;
            const std::vector<uint32_t> &before;
            const std::vector<uint32_t> &after;
        };
        for (const Transition &transition : {Transition{BlinkPhase::Off, lit, off}, Transition{BlinkPhase::Lit, off, lit}})
        {
            int strangers = 0;
            lcd.ObserveWrites(
                [&]
                {
                    const std::vector<uint32_t> seen = read();
                    for (size_t i = 0; i < seen.size(); ++i)
                        if (seen[i] != transition.before[i] && seen[i] != transition.after[i])
                            ++strangers;
                });
            scenario.screen.RedrawHighlightedZone(screenModel, transition.to);
            lcd.ObserveWrites(nullptr);
            checks.Expect(strangers == 0, name + (transition.to == BlinkPhase::Off ? " (vers l'éteint)" : " (vers l'allumé)") + " : la carte ne passe que de la phase d'avant à la phase d'après");
        }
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
    {
        CheckZoneBlink(checks, lcd, "zone " + std::to_string(zone) + " choisie", Vote(zone));
        CheckVoteOffPhaseIsTheScreenWithNothingChosen(checks, lcd, zone);
        CheckZoneBlinkShowsNothingBetweenThePhases(checks, lcd, "zone " + std::to_string(zone) + " choisie", Vote(zone));
    }
    // Le résultat : la bonne réponse clignote, la zone du joueur (fausse ou juste, voisine au-dessus, en dessous ou à côté) garde son cadre et son étiquette, dont la pilule déborde dans la région redessinée.
    for (size_t correct = 0; correct < choices.size(); ++correct)
        for (size_t player = 0; player < choices.size(); ++player)
            CheckZoneBlink(checks, lcd, "bonne réponse " + std::string(1, static_cast<char>('A' + correct)) + ", joueur " + std::string(1, static_cast<char>('A' + player)), Result(correct, player));
    CheckZoneBlink(checks, lcd, "bonne réponse A, joueur sans réponse", Result(0, std::nullopt));
    CheckZoneBlinkShowsNothingBetweenThePhases(checks, lcd, "bonne réponse B, joueur D", Result(1, 3));
    CheckZoneRedrawWithoutHighlight(checks, lcd, "aucune zone en évidence", MarkedZonesScreen{"Question 3", choices});
    CheckZoneRedrawWithoutHighlight(checks, lcd, "zone en évidence sans texte", MarkedZonesScreen{"Question 3", {"Oui", "Non"}, 3});

    CheckBannerBlink(checks, lcd, "« À toi ! »", StatusBannerScreen{"", "À toi !", speedTitle, "Réponds à voix haute"}, true);
    CheckBannerBlink(checks, lcd, "« X a buzzé »", StatusBannerScreen{"Jérôme", " a buzzé", speedTitle, ""}, false);
    CheckBannerBlink(checks, lcd, "« Validé »", SpeedResultScreen{"Validé · +10 pts", "Bonne réponse", "La Loire", SpeedVerdict::Validated}, true);
    CheckBannerBlink(checks, lcd, "« Raté »", SpeedResultScreen{"Raté", "Bonne réponse", "La Loire", SpeedVerdict::Missed}, false);
    CheckBannerBlink(checks, lcd, "« Question terminée »", SpeedResultScreen{"Question terminée", "Bonne réponse", "La Loire", SpeedVerdict::Over}, false);

    return checks.Report();
}
