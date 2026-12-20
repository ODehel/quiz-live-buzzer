// Sonde jetable du déchirement de l'écran au clignotement (décisions #244 et #245), compilée par l'env `esp32-tearing-probe` seulement, à la place de `src/main.cpp`.
// Elle mesure sur la dalle du Basic, à 15 MHz, deux scénarios (vrai clignotement, envoi plein écran) à trois paliers de Wi-Fi (coupé, connecté au repos, connecté
// sous un flot UDP), et écrit des lignes `PROBE ...` sur le port série : le contrat lu par le script de smoke est `README.md`. `src/Lgfx.h` et `src/GfxScreen.h` sont
// repris tels quels ; le Wi-Fi est celui de la configuration enregistrée, relue sans être écrite, rejoint par les adaptateurs du firmware normal
// (`PreferencesConfigurationStorage`, `ArduinoWifiStation`, `ArduinoClock`, `ArduinoSleeper`). Retirée avec le correctif du déchirement.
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
    // Le bandeau fixe du haut des écrans de la sonde, et la grille du bas : hors de toute région touchée par un scénario, ils montrent un décalage ou un dédoublement.
    constexpr int BannerHeight = 60;
    constexpr int GridTop = 360;
    constexpr int GridStep = 20;
    // Le rétro-éclairage du Basic, allumé comme dans `src/main.cpp`.
    constexpr int BasicBacklightPin = 2;
    // S1 : la zone D (en bas à droite) en évidence, pour que le bandeau du haut, l'en-tête et les cartes du haut restent hors de la région redessinée.
    constexpr size_t BlinkingZone = 3;
    // La tâche qui jette le flot UDP : sur le cœur 0 (celui du pilote Wi-Fi), loin de `loopTask` (cœur 1) qui dessine et chronomètre ; priorité 1, celle de `loopTask`,
    // sous les tâches du Wi-Fi et de lwIP. Pile en octets (ESP-IDF).
    constexpr BaseType_t DrainCore = 0;
    constexpr UBaseType_t DrainPriority = 1;
    constexpr uint32_t DrainStackBytes = 4096;

    LGFX lcd;
    GfxScreen gfxScreen{lcd};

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
        case Scenario::FullScreenPush:
            return label + " · envoi plein écran";
        }
        return label;
    }

    // L'écran de fond stable de la sonde, sur la dalle ou dans un sprite : le bandeau fixe (or), trois lignes centrées, la grille du bas.
    void DrawBackdrop(lgfx::LGFXBase &canvas, const std::string &title, const std::string &subtitle, const std::string &note)
    {
        const int width = canvas.width();
        const int height = canvas.height();
        canvas.fillScreen(Palette::Background);
        canvas.fillRect(0, 0, width, BannerHeight, Palette::Gold);
        for (int x = 0; x < width; x += GridStep)
            canvas.drawFastVLine(x, GridTop, height - GridTop, Palette::White);
        for (int y = GridTop; y < height; y += GridStep)
            canvas.drawFastHLine(0, y, width, Palette::White);
        canvas.setTextSize(1);
        canvas.setTextDatum(middle_center);
        canvas.loadFont(OswaldRegular30Vlw);
        canvas.setTextColor(Palette::Ink);
        canvas.drawString("BANDEAU FIXE · SONDE DE DÉCHIREMENT", width / 2, BannerHeight / 2);
        canvas.setTextColor(Palette::Lavender);
        canvas.drawString(note.c_str(), width / 2, 300);
        canvas.loadFont(OswaldRegular48Vlw);
        canvas.setTextColor(Palette::White);
        canvas.drawString(title.c_str(), width / 2, 140);
        canvas.drawString(subtitle.c_str(), width / 2, 220);
        canvas.unloadFont();
    }

    // La pause avant un scénario : l'écran « Pause », la ligne `PROBE WAIT`, puis l'attente d'un octet sur le port série (les octets reçus avant la ligne sont jetés).
    // Le flot UDP, lui, continue d'être jeté par sa tâche.
    void WaitForGo(Scenario next, Stage stage)
    {
        DrawBackdrop(lcd, std::string("Pause · ") + StageTitle(stage), "Prochain : " + Title(next), "Réponds dans le script, il relance la mesure");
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

    // S1 : un vote réel dessiné par `GfxScreen`, puis `RedrawHighlightedZone` en alternant les phases, comme `RetainingScreen` en partie.
    void PlayZoneBlink(Stage stage)
    {
        const TopBar topBar = TopBar::ForAccount("quiz_buzzer_02");
        const std::vector<std::string> choices{"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"};
        const ColoredText header{std::string(Label(Scenario::ZoneBlink)) + " · " + StageTitle(stage)};
        const MarkedZonesScreen vote{header, choices, BlinkingZone, std::nullopt, ColoredText{}, true, topBar.playerColor};
        gfxScreen.Display(topBar, vote);
        PlaySteps(Scenario::ZoneBlink, stage, [&vote](size_t step) { gfxScreen.RedrawHighlightedZone(vote, BlinkPhaseOfStep(step)); });
    }

    // S3 : l'écran de fond préparé une fois dans un sprite de la taille de la dalle (16 bits, PSRAM), envoyé en entier à chaque action, comme la PR #308.
    void PlayFullScreenPush(Stage stage)
    {
        lgfx::LGFX_Sprite frame{&lcd};
        frame.setPsram(true);
        frame.setColorDepth(lcd.getColorDepth());
        if (!frame.createSprite(lcd.width(), lcd.height()))
        {
            PrintLine(ErrorLine(Scenario::FullScreenPush, stage, "no-psram"));
            return;
        }
        DrawBackdrop(frame, Title(Scenario::FullScreenPush), StageTitle(stage), "Image entière envoyée du sprite à la dalle toutes les 500 ms");
        frame.pushSprite(0, 0);
        PlaySteps(Scenario::FullScreenPush, stage, [&frame](size_t) { frame.pushSprite(0, 0); });
    }

    void Play(Scenario scenario, Stage stage)
    {
        switch (scenario)
        {
        case Scenario::ZoneBlink:
            PlayZoneBlink(stage);
            return;
        case Scenario::FullScreenPush:
            PlayFullScreenPush(stage);
            return;
        }
    }

    // Rejoint le Wi-Fi enregistré (30 s au plus), puis écoute le flot UDP : la ligne `PROBE WIFI` ne part qu'une fois la tâche qui le jette lancée.
    // Sans valeur : Wi-Fi rejoint.
    std::optional<WifiFailure> JoinWifiAndListen()
    {
        DrawBackdrop(lcd, "Connexion au Wi-Fi", "enregistré, 30 s au plus", "La configuration du buzzer est relue, jamais écrite");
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

// Toute la mesure tient dans `setup()` : pour chaque palier, les deux scénarios, chacun après sa pause ; le Wi-Fi rejoint avant le premier palier qui s'en sert.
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
                DrawBackdrop(lcd, "Fin de la mesure", "Wi-Fi non rejoint", "Raison sur le port série ; reflasher le firmware normal (env esp32)");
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
    DrawBackdrop(lcd, "Fin de la mesure", "Tous les passages sont mesurés", "Débrancher, puis reflasher le firmware normal (env esp32)");
}

void loop()
{
    delay(1000);
}
