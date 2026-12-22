// Sonde jetable du déchirement de l'écran aux redessins partiels (décisions #244, #245 et #247), compilée par l'env `esp32-tearing-probe` seulement, à la place de `src/main.cpp`.
// Elle mesure sur la dalle du Basic, à 15 MHz, trois scénarios (vrai clignotement, chrono seul, chrono et clignotement ensemble) à trois paliers de Wi-Fi (coupé, connecté au repos, connecté
// sous un flot UDP), et écrit des lignes `PROBE ...` sur le port série : le contrat lu par le script de smoke est `README.md`. `src/Lgfx.h` et `src/GfxScreen.h` sont
// repris tels quels ; le Wi-Fi est celui de la configuration enregistrée, relue sans être écrite, rejoint par les adaptateurs du firmware normal
// (`PreferencesConfigurationStorage`, `ArduinoWifiStation`, `ArduinoClock`, `ArduinoSleeper`). Retirée quand la mesure aura confirmé le correctif du déchirement.
#include <Arduino.h>
#include <optional>
#include <string>
#include "Lgfx.h"
#include "GfxScreen.h"
#include "ProbePlan.h"
#include "../probe-common/ProbeDevice.h"

using namespace TearingProbe;
using namespace ProbeDevice;

namespace
{
    // Le titre du bandeau fixe des écrans de pause.
    const std::string Banner = "BANDEAU FIXE · SONDE DE DÉCHIREMENT";
    // Le rétro-éclairage du Basic, allumé comme dans `src/main.cpp`.
    constexpr int BasicBacklightPin = 2;
    // S1 : la zone D (en bas à droite) en évidence, pour que le bandeau du haut, l'en-tête et les cartes du haut restent hors de la région redessinée.
    constexpr size_t BlinkingZone = 3;

    LGFX lcd;

    std::string Title(Scenario scenario)
    {
        const std::string label = Label(scenario);
        switch (scenario)
        {
        case Scenario::ZoneBlink:
            return label + " · vrai clignotement";
        case Scenario::CountdownTick:
            return label + " · chrono seul";
        case Scenario::CountdownAndBlink:
            return label + " · chrono et clignotement";
        }
        return label;
    }

    // La pause avant un scénario : l'écran « Pause », puis l'attente d'un octet sur le port série.
    void WaitForGo(Scenario next, Stage stage)
    {
        DrawBackdrop(lcd, Banner, std::string("Pause · ") + StageTitle(stage), "Prochain : " + Title(next), "Réponds dans le script, il relance la mesure");
        WaitForByte(WaitLine(next, stage));
    }

    std::string Header(Scenario scenario, Stage stage)
    {
        return std::string(Label(scenario)) + " · " + StageTitle(stage);
    }

    // S1 : un vote réel dessiné par `GfxScreen`, puis `RedrawHighlightedZone` en alternant les phases, comme `RetainingScreen` en partie.
    void PlayZoneBlink(GfxScreen &gfxScreen, Stage stage)
    {
        const MarkedZonesScreen vote = Vote(Header(Scenario::ZoneBlink, stage), BlinkingZone, std::nullopt);
        gfxScreen.Display(GameTopBar, vote);
        PlaySteps(Scenario::ZoneBlink, stage, [&gfxScreen, &vote](size_t step) { gfxScreen.RedrawHighlightedZone(vote, BlinkPhaseOfStep(step)); });
    }

    // S4 : la question et son chrono, puis `RedrawCountdown` à une nouvelle seconde, comme `RetainingScreen` à chaque changement de la seconde affichée.
    void PlayCountdownTick(GfxScreen &gfxScreen, Stage stage)
    {
        ZonesScreen question{Choices, Header(Scenario::CountdownTick, stage), CountdownOfStep(0)};
        gfxScreen.Display(GameTopBar, question);
        PlaySteps(Scenario::CountdownTick, stage,
                  [&gfxScreen, &question](size_t step)
                  {
                      question.countdown = CountdownOfStep(step);
                      gfxScreen.RedrawCountdown(question);
                  });
    }

    // Un `GfxScreen` neuf par passage : il retient la police chargée dans la dalle, que l'écran de pause vient de changer sans lui.
    void Play(Scenario scenario, Stage stage)
    {
        GfxScreen gfxScreen{lcd};
        switch (scenario)
        {
        case Scenario::ZoneBlink:
            PlayZoneBlink(gfxScreen, stage);
            return;
        case Scenario::CountdownTick:
            PlayCountdownTick(gfxScreen, stage);
            return;
        case Scenario::CountdownAndBlink:
            PlayCountdownAndBlink(gfxScreen, scenario, stage, Header(scenario, stage));
            return;
        }
    }
}

// Toute la mesure tient dans `setup()` : pour chaque palier, les trois scénarios, chacun après sa pause ; le Wi-Fi rejoint avant le premier palier qui s'en sert.
void setup()
{
    BeginProbe();
    pinMode(BasicBacklightPin, OUTPUT);
    digitalWrite(BasicBacklightPin, HIGH);
    lcd.init();
    PrintLine(StartLine(PixelFrequencyHz));

    bool wifiJoined = false;
    for (const Stage stage : Stages)
    {
        if (UsesWifi(stage) && !wifiJoined)
        {
            const std::optional<WifiFailure> failure = JoinWifiAndListen(lcd, Banner);
            if (failure)
            {
                PrintLine(WifiErrorLine(*failure));
                FinishProbe(lcd, Banner, "Wi-Fi non rejoint", "Raison sur le port série ; reflasher le firmware normal (env esp32)");
                return;
            }
            wifiJoined = true;
        }
        for (const Scenario scenario : Scenarios)
        {
            WaitForGo(scenario, stage);
            Play(scenario, stage);
        }
    }

    FinishProbe(lcd, Banner, "Tous les passages sont mesurés", "Débrancher, puis reflasher le firmware normal (env esp32)");
}

void loop()
{
    delay(1000);
}
