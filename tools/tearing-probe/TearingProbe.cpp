// Sonde jetable du déchirement de l'écran aux redessins partiels (décisions #244, #245 et #247), compilée par l'env `esp32-tearing-probe` seulement, à la place de `src/main.cpp`.
// Elle mesure sur la dalle du Basic, à 15 MHz, trois scénarios (vrai clignotement, chrono seul, chrono et clignotement ensemble) à trois paliers de Wi-Fi (coupé, connecté au repos, connecté
// sous un flot UDP), et écrit des lignes `PROBE ...` sur le port série : le contrat lu par le script de smoke est `README.md`. `src/Lgfx.h` et `src/GfxScreen.h` sont
// repris tels quels ; le Wi-Fi est celui de la configuration enregistrée, relue sans être écrite, rejoint par les adaptateurs du firmware normal
// (`PreferencesConfigurationStorage`, `ArduinoWifiStation`, `ArduinoClock`, `ArduinoSleeper`). Retirée quand la mesure aura confirmé le correctif du déchirement.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_timer.h>
#include <array>
#include <atomic>
#include <optional>
#include <string>
#include <vector>
#include "Lgfx.h"
#include "GfxScreen.h"
#include "ProbePlan.h"
#include "ArduinoClock.h"
#include "ArduinoSleeper.h"
#include "ArduinoWifiStation.h"
#include "ConfigurationStore.h"
#include "PreferencesConfigurationStorage.h"
#include "StationConnection.h"

using namespace TearingProbe;

namespace
{
    // Le bandeau fixe du haut des écrans de pause, et leur grille du bas.
    constexpr int BannerHeight = 60;
    constexpr int GridTop = 360;
    constexpr int GridStep = 20;
    // Le rétro-éclairage du Basic, allumé comme dans `src/main.cpp`.
    constexpr int BasicBacklightPin = 2;
    // S1 : la zone D (en bas à droite) en évidence, pour que le bandeau du haut, l'en-tête et les cartes du haut restent hors de la région redessinée.
    constexpr size_t BlinkingZone = 3;
    // S5 : la zone B, dont l'étiquette déborde sur le chrono : les deux régions redessinées se touchent.
    constexpr size_t ZoneUnderTheCountdown = 1;
    // La tâche qui jette le flot UDP : sur le cœur 0 (celui du pilote Wi-Fi), loin de `loopTask` (cœur 1) qui dessine et chronomètre ; priorité 1, celle de `loopTask`,
    // sous les tâches du Wi-Fi et de lwIP. Pile en octets (ESP-IDF).
    constexpr BaseType_t DrainCore = 0;
    constexpr UBaseType_t DrainPriority = 1;
    constexpr uint32_t DrainStackBytes = 4096;

    LGFX lcd;

    // Le Wi-Fi du firmware normal, mêmes adaptateurs, même attente (`src/main.cpp`) ; la configuration n'est que lue (`JoinSavedWifi`).
    PreferencesConfigurationStorage configurationStorage;
    ConfigurationStore configurationStore{configurationStorage};
    ArduinoClock arduinoClock;
    ArduinoSleeper arduinoSleeper;
    ArduinoWifiStation wifiStation;
    StationConnection stationConnection{wifiStation, arduinoClock, arduinoSleeper};

    // Le flot UDP du script : lu et jeté par la tâche `DrainDatagrams`, seule à toucher `udp` après `begin` ; `receivedBytes` est remis à zéro au début d'un scénario
    // et lu à sa fin par `loopTask`.
    WiFiUDP udp;
    std::atomic<uint32_t> receivedBytes{0};

    void PrintLine(const std::string &line)
    {
        Serial.println(line.c_str());
    }

    // Lit et jette les datagrammes reçus, sans fin, en comptant leurs octets. `parsePacket` (framework 2.0.17) lit au plus 1 460 octets d'un datagramme (le reste est
    // perdu, non compté) et rend 0 quand rien n'attend ; `flush` jette le datagramme lu. Entre deux salves, 1 tick (1 ms) rend le cœur aux autres tâches.
    void DrainDatagrams(void *)
    {
        for (;;)
        {
            for (int length = udp.parsePacket(); length > 0; length = udp.parsePacket())
            {
                receivedBytes.fetch_add(static_cast<uint32_t>(length), std::memory_order_relaxed);
                udp.flush();
            }
            vTaskDelay(1);
        }
    }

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

    // L'écran de fond stable de la sonde : le bandeau fixe (or), trois lignes centrées, la grille du bas.
    void DrawBackdrop(const std::string &title, const std::string &subtitle, const std::string &note)
    {
        const int width = lcd.width();
        const int height = lcd.height();
        lcd.fillScreen(Palette::Background);
        lcd.fillRect(0, 0, width, BannerHeight, Palette::Gold);
        for (int x = 0; x < width; x += GridStep)
            lcd.drawFastVLine(x, GridTop, height - GridTop, Palette::White);
        for (int y = GridTop; y < height; y += GridStep)
            lcd.drawFastHLine(0, y, width, Palette::White);
        lcd.setTextSize(1);
        lcd.setTextDatum(middle_center);
        lcd.loadFont(OswaldRegular30Vlw);
        lcd.setTextColor(Palette::Ink);
        lcd.drawString("BANDEAU FIXE · SONDE DE DÉCHIREMENT", width / 2, BannerHeight / 2);
        lcd.setTextColor(Palette::Lavender);
        lcd.drawString(note.c_str(), width / 2, 300);
        lcd.loadFont(OswaldRegular48Vlw);
        lcd.setTextColor(Palette::White);
        lcd.drawString(title.c_str(), width / 2, 140);
        lcd.drawString(subtitle.c_str(), width / 2, 220);
        lcd.unloadFont();
    }

    // La pause avant un scénario : l'écran « Pause », la ligne `PROBE WAIT`, puis l'attente d'un octet sur le port série (les octets reçus avant la ligne sont jetés).
    // Le flot UDP, lui, continue d'être jeté par sa tâche.
    void WaitForGo(Scenario next, Stage stage)
    {
        DrawBackdrop(std::string("Pause · ") + StageTitle(stage), "Prochain : " + Title(next), "Réponds dans le script, il relance la mesure");
        while (Serial.available() > 0)
            Serial.read();
        PrintLine(WaitLine(next, stage));
        while (Serial.available() == 0)
            delay(10);
        delay(50); // le reste de la réponse (fin de ligne) arrive : jeté aussi
        while (Serial.available() > 0)
            Serial.read();
    }

    // Les `StepsPerScenario` actions d'un scénario, une toutes les `StepMilliseconds`, chacune chronométrée ; une ligne par action, puis la ligne de fin avec les octets
    // UDP reçus depuis `BEGIN`.
    template <typename Action>
    void PlaySteps(Scenario scenario, Stage stage, Action action)
    {
        receivedBytes.store(0, std::memory_order_relaxed);
        PrintLine(BeginLine(scenario, stage));
        StepDurations durations;
        TickType_t lastWake = xTaskGetTickCount();
        for (size_t step = 1; step <= StepsPerScenario; ++step)
        {
            vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(StepMilliseconds));
            const int64_t start = esp_timer_get_time();
            action(step);
            const auto microseconds = static_cast<uint32_t>(esp_timer_get_time() - start);
            durations.Add(microseconds);
            PrintLine(StepLine(scenario, stage, step, microseconds));
        }
        PrintLine(EndLine(scenario, stage, durations, receivedBytes.load(std::memory_order_relaxed)));
    }

    // Les écrans de jeu des scénarios, tels que le firmware normal les affiche : l'en-tête porte le scénario et son palier à la place de « Question N ».
    const TopBar GameTopBar = TopBar::ForAccount("quiz_buzzer_02");
    const std::vector<std::string> Choices{"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"};

    std::string Header(Scenario scenario, Stage stage)
    {
        return std::string(Label(scenario)) + " · " + StageTitle(stage);
    }

    MarkedZonesScreen Vote(Scenario scenario, Stage stage, size_t chosenZone, const std::optional<Countdown> &countdown)
    {
        return MarkedZonesScreen{Header(scenario, stage), Choices, chosenZone, std::nullopt, ColoredText{}, true, GameTopBar.playerColor, countdown};
    }

    // S1 : un vote réel dessiné par `GfxScreen`, puis `RedrawHighlightedZone` en alternant les phases, comme `RetainingScreen` en partie.
    void PlayZoneBlink(GfxScreen &gfxScreen, Stage stage)
    {
        const MarkedZonesScreen vote = Vote(Scenario::ZoneBlink, stage, BlinkingZone, std::nullopt);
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

    // S5 : un vote réel sur la carte B et son chrono ; la seconde et la phase changent dans la même action, dans l'ordre de `RetainingScreen::Animate` (le chrono, puis la zone, chacun aux valeurs du tour).
    void PlayCountdownAndBlink(GfxScreen &gfxScreen, Stage stage)
    {
        MarkedZonesScreen vote = Vote(Scenario::CountdownAndBlink, stage, ZoneUnderTheCountdown, CountdownOfStep(0));
        gfxScreen.Display(GameTopBar, vote);
        PlaySteps(Scenario::CountdownAndBlink, stage,
                  [&gfxScreen, &vote](size_t step)
                  {
                      vote.countdown = CountdownOfStep(step);
                      gfxScreen.RedrawCountdown(vote, BlinkPhaseOfStep(step));
                      gfxScreen.RedrawHighlightedZone(vote, BlinkPhaseOfStep(step));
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
            PlayCountdownAndBlink(gfxScreen, stage);
            return;
        }
    }

    // Rejoint le Wi-Fi enregistré (30 s au plus), puis écoute le flot UDP : la ligne `PROBE WIFI` ne part qu'une fois la tâche qui le jette lancée.
    // Sans valeur : Wi-Fi rejoint.
    std::optional<WifiFailure> JoinWifiAndListen()
    {
        DrawBackdrop("Connexion au Wi-Fi", "enregistré, 30 s au plus", "La configuration du buzzer est relue, jamais écrite");
        const std::optional<WifiFailure> failure = JoinSavedWifi(configurationStore, stationConnection);
        if (failure)
            return failure;
        udp.begin(UdpPort);
        xTaskCreatePinnedToCore(DrainDatagrams, "udp-drain", DrainStackBytes, nullptr, DrainPriority, nullptr, DrainCore);
        const IPAddress address = WiFi.localIP();
        PrintLine(WifiLine({address[0], address[1], address[2], address[3]}, WiFi.RSSI()));
        return std::nullopt;
    }
}

// Toute la mesure tient dans `setup()` : pour chaque palier, les trois scénarios, chacun après sa pause ; le Wi-Fi rejoint avant le premier palier qui s'en sert.
void setup()
{
    // Comme `src/main.cpp`, avant tout `WiFi.begin` : le pilote Wi-Fi garde ses réglages en RAM (`WIFI_STORAGE_RAM`), il n'écrit rien dans la partition `nvs`.
    WiFi.persistent(false);
    Serial.begin(115200);
    pinMode(BasicBacklightPin, OUTPUT);
    digitalWrite(BasicBacklightPin, HIGH);
    lcd.init();
    PrintLine(StartLine(PixelFrequencyHz));

    bool wifiJoined = false;
    for (const Stage stage : Stages)
    {
        if (UsesWifi(stage) && !wifiJoined)
        {
            const std::optional<WifiFailure> failure = JoinWifiAndListen();
            if (failure)
            {
                PrintLine(WifiErrorLine(*failure));
                PrintLine(DoneLine());
                DrawBackdrop("Fin de la mesure", "Wi-Fi non rejoint", "Raison sur le port série ; reflasher le firmware normal (env esp32)");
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

    PrintLine(DoneLine());
    DrawBackdrop("Fin de la mesure", "Tous les passages sont mesurés", "Débrancher, puis reflasher le firmware normal (env esp32)");
}

void loop()
{
    delay(1000);
}
