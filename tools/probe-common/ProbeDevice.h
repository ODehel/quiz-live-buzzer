#ifndef PROBE_COMMON_PROBE_DEVICE_H
#define PROBE_COMMON_PROBE_DEVICE_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_timer.h>
#include <atomic>
#include <optional>
#include <string>
#include <vector>
#include "ArduinoClock.h"
#include "ArduinoSleeper.h"
#include "ArduinoWifiStation.h"
#include "ConfigurationStore.h"
#include "GfxScreen.h"
#include "PreferencesConfigurationStorage.h"
#include "ProbeBasics.h"
#include "StationConnection.h"

// Le code de la carte commun aux sondes de l'écran : port série, écrans de pause, flot UDP, Wi-Fi enregistré, S5. Inclus par un seul fichier `.cpp` par programme.
// `src/GfxScreen.h` et les adaptateurs du Wi-Fi du firmware normal sont repris tels quels. Compile avec Arduino 2.0.17 et 3.3.9.
namespace ProbeDevice
{
    using namespace ProbeBasics;

    // Le bandeau fixe du haut des écrans de pause, et leur grille du bas.
    inline constexpr int BannerHeight = 60;
    inline constexpr int GridTop = 360;
    inline constexpr int GridStep = 20;
    // S5 : la zone B, dont l'étiquette déborde sur le chrono : les deux régions redessinées se touchent.
    inline constexpr size_t ZoneUnderTheCountdown = 1;
    // La tâche qui jette le flot UDP : sur le cœur 0 (celui du pilote Wi-Fi), loin de `loopTask` (cœur 1) qui dessine et chronomètre ; priorité 1, celle de `loopTask`,
    // sous les tâches du Wi-Fi et de lwIP. Pile en octets (ESP-IDF).
    inline constexpr BaseType_t DrainCore = 0;
    inline constexpr UBaseType_t DrainPriority = 1;
    inline constexpr uint32_t DrainStackBytes = 4096;

    // Le Wi-Fi du firmware normal, mêmes adaptateurs, même attente (`src/main.cpp`) ; la configuration n'est que lue (`JoinSavedWifi`).
    inline PreferencesConfigurationStorage configurationStorage;
    inline ConfigurationStore configurationStore{configurationStorage};
    inline ArduinoClock arduinoClock;
    inline ArduinoSleeper arduinoSleeper;
    inline ArduinoWifiStation wifiStation;
    inline StationConnection stationConnection{wifiStation, arduinoClock, arduinoSleeper};

    // Le flot UDP du script : lu et jeté par la tâche `DrainDatagrams`, seule à toucher `udp` après `begin` ; `receivedBytes` est remis à zéro au début d'un scénario
    // et lu à sa fin par `loopTask`.
    inline WiFiUDP udp;
    inline std::atomic<uint32_t> receivedBytes{0};

    // Les écrans de jeu des scénarios, tels que le firmware normal les affiche : l'en-tête porte le scénario et son palier à la place de « Question N ».
    inline const TopBar GameTopBar = TopBar::ForAccount("quiz_buzzer_02");
    inline const std::vector<std::string> Choices{"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"};

    inline void PrintLine(const std::string &line)
    {
        Serial.println(line.c_str());
    }

    // À appeler en premier dans `setup()`. Comme `src/main.cpp`, avant tout `WiFi.begin` : le pilote Wi-Fi garde ses réglages en RAM (`WIFI_STORAGE_RAM`), il n'écrit pas
    // le Wi-Fi rejoint dans la partition `nvs`.
    inline void BeginProbe()
    {
        WiFi.persistent(false);
        Serial.begin(115200);
    }

    // Lit et jette les datagrammes reçus, sans fin, en comptant leurs octets. `parsePacket` lit au plus 1 460 octets d'un datagramme (le reste est
    // perdu, non compté) et rend 0 quand rien n'attend ; `flush` jette le datagramme lu. Entre deux salves, 1 tick (1 ms) rend le cœur aux autres tâches.
    inline void DrainDatagrams(void *)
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

    // L'écran de fond stable des sondes : le bandeau fixe (or), trois lignes centrées, la grille du bas.
    inline void DrawBackdrop(lgfx::LGFX_Device &lcd, const std::string &banner, const std::string &title, const std::string &subtitle, const std::string &note)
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
        lcd.drawString(banner.c_str(), width / 2, BannerHeight / 2);
        lcd.setTextColor(Palette::Lavender);
        lcd.drawString(note.c_str(), width / 2, 300);
        lcd.loadFont(OswaldRegular48Vlw);
        lcd.setTextColor(Palette::White);
        lcd.drawString(title.c_str(), width / 2, 140);
        lcd.drawString(subtitle.c_str(), width / 2, 220);
        lcd.unloadFont();
    }

    // Écrit la ligne `PROBE WAIT`, puis attend un octet sur le port série, sans limite de temps (les octets reçus avant la ligne sont jetés).
    // Le flot UDP, lui, continue d'être jeté par sa tâche.
    inline void WaitForByte(const std::string &waitLine)
    {
        while (Serial.available() > 0)
            Serial.read();
        PrintLine(waitLine);
        while (Serial.available() == 0)
            delay(10);
        delay(50); // le reste de la réponse (fin de ligne) arrive : jeté aussi
        while (Serial.available() > 0)
            Serial.read();
    }

    // Le début d'un scénario : le compte des octets UDP repart de zéro.
    template <typename Scenario, typename Stage>
    void BeginScenario(Scenario scenario, Stage stage)
    {
        receivedBytes.store(0, std::memory_order_relaxed);
        PrintLine(BeginLine(scenario, stage));
    }

    // Les `StepsPerScenario` actions d'un scénario, une toutes les `StepMilliseconds`, chacune chronométrée ; une ligne par action, puis la ligne de fin avec les octets
    // UDP reçus depuis `BEGIN`.
    template <typename Scenario, typename Stage, typename Action>
    void PlaySteps(Scenario scenario, Stage stage, Action action)
    {
        BeginScenario(scenario, stage);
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

    inline MarkedZonesScreen Vote(const std::string &header, size_t chosenZone, const std::optional<Countdown> &countdown)
    {
        return MarkedZonesScreen{header, Choices, chosenZone, std::nullopt, ColoredText{}, true, GameTopBar.playerColor, countdown};
    }

    // S5 : un vote réel sur la carte B et son chrono ; la seconde et la phase changent dans la même action, dans l'ordre de `RetainingScreen::Animate` (le chrono, puis la zone, chacun aux valeurs du tour).
    template <typename Scenario, typename Stage>
    void PlayCountdownAndBlink(GfxScreen &gfxScreen, Scenario scenario, Stage stage, const std::string &header)
    {
        MarkedZonesScreen vote = Vote(header, ZoneUnderTheCountdown, CountdownOfStep(0));
        gfxScreen.Display(GameTopBar, vote);
        PlaySteps(scenario, stage,
                  [&gfxScreen, &vote](size_t step)
                  {
                      vote.countdown = CountdownOfStep(step);
                      gfxScreen.RedrawCountdown(vote, BlinkPhaseOfStep(step));
                      gfxScreen.RedrawHighlightedZone(vote, BlinkPhaseOfStep(step));
                  });
    }

    // Rejoint le Wi-Fi enregistré (30 s au plus), puis écoute le flot UDP : la ligne `PROBE WIFI` ne part qu'une fois la tâche qui le jette lancée.
    // Sans valeur : Wi-Fi rejoint.
    inline std::optional<WifiFailure> JoinWifiAndListen(lgfx::LGFX_Device &lcd, const std::string &banner)
    {
        DrawBackdrop(lcd, banner, "Connexion au Wi-Fi", "enregistré, 30 s au plus", "La configuration du buzzer est relue, jamais écrite");
        const std::optional<WifiFailure> failure = JoinSavedWifi(configurationStore, stationConnection);
        if (failure)
            return failure;
        udp.begin(UdpPort);
        xTaskCreatePinnedToCore(DrainDatagrams, "udp-drain", DrainStackBytes, nullptr, DrainPriority, nullptr, DrainCore);
        const IPAddress address = WiFi.localIP();
        PrintLine(WifiLine({address[0], address[1], address[2], address[3]}, WiFi.RSSI()));
        return std::nullopt;
    }

    // La fin de la mesure : `PROBE DONE`, puis l'écran « Fin de la mesure ».
    inline void FinishProbe(lgfx::LGFX_Device &lcd, const std::string &banner, const std::string &outcome, const std::string &note)
    {
        PrintLine(DoneLine());
        DrawBackdrop(lcd, banner, "Fin de la mesure", outcome, note);
    }
}

#endif
