// Sonde jetable du déchirement de l'écran au clignotement (décision #244), compilée par l'env `esp32-tearing-probe` seulement, à la place de `src/main.cpp`.
// Elle mesure sur la dalle du Basic trois scénarios (vrai clignotement, écriture en PSRAM hors image, envoi plein écran) à 15, 12 puis 10 MHz, et écrit des lignes
// `PROBE ...` sur le port série : le contrat lu par le script de smoke est `README.md`. `src/Lgfx.h` et `src/GfxScreen.h` sont repris tels quels ; seule la fréquence de pixel
// du bus est changée, avant `lcd.init()`, par la configuration publique de `LGFX`. Retirée avec le correctif du déchirement.
#include <Arduino.h>
#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Lgfx.h"
#include "GfxScreen.h"
#include "ProbePlan.h"

using namespace TearingProbe;

namespace
{
    // Une image entière de la dalle en RVB 565 : la taille du tampon d'image que LovyanGFX lit en PSRAM (800 × 480 × 2 = 768 000 octets).
    constexpr size_t FrameBytes = static_cast<size_t>(BoardPanel.width) * BoardPanel.height * 2;
    // Le bandeau fixe du haut des écrans de la sonde, et la grille du bas : hors de toute région touchée par un scénario, ils montrent un décalage ou un dédoublement.
    constexpr int BannerHeight = 60;
    constexpr int GridTop = 360;
    constexpr int GridStep = 20;
    // Le rétro-éclairage du Basic, allumé comme dans `src/main.cpp`.
    constexpr int BasicBacklightPin = 2;
    // S1 : la zone D (en bas à droite) en évidence, pour que le bandeau du haut, l'en-tête et les cartes du haut restent hors de la région redessinée.
    constexpr size_t BlinkingZone = 3;
    // Tous les passages se jouent Wi-Fi coupé : le Wi-Fi n'est jamais démarré.
    constexpr Stage MeasuredStage = Stage::Off;

    // Gardés à travers `esp_restart()` (pas à la mise sous tension) : la fréquence suivante à mesurer et sa marque (`FrequencyIndexAtBoot`).
    RTC_NOINIT_ATTR uint32_t retainedMarker;
    RTC_NOINIT_ATTR uint32_t retainedIndex;

    LGFX lcd;
    GfxScreen gfxScreen{lcd};

    struct PsramFree
    {
        void operator()(uint8_t *buffer) const { heap_caps_free(buffer); }
    };
    using PsramBuffer = std::unique_ptr<uint8_t, PsramFree>;

    PsramBuffer AllocatePsram(size_t bytes)
    {
        return PsramBuffer{static_cast<uint8_t *>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT))};
    }

    void PrintLine(const std::string &line)
    {
        Serial.println(line.c_str());
    }

    std::string MegahertzText(uint32_t frequencyHz)
    {
        return std::to_string(frequencyHz / 1000000) + " MHz";
    }

    std::string Title(Scenario scenario)
    {
        const std::string label = Label(scenario);
        switch (scenario)
        {
        case Scenario::ZoneBlink:
            return label + " · vrai clignotement";
        case Scenario::PsramWrite:
            return label + " · écriture PSRAM hors image";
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
    void WaitForGo(Scenario next, uint32_t frequencyHz)
    {
        DrawBackdrop(lcd, "Pause", "Prochain : " + Title(next) + " · " + MegahertzText(frequencyHz), "Réponds dans le script, il relance la mesure");
        while (Serial.available() > 0)
            Serial.read();
        PrintLine(WaitLine(next, MeasuredStage));
        while (Serial.available() == 0)
            delay(10);
        delay(50); // le reste de la réponse (fin de ligne) arrive : jeté aussi
        while (Serial.available() > 0)
            Serial.read();
    }

    // Les `StepsPerScenario` actions d'un scénario, une toutes les `StepMilliseconds`, chacune chronométrée ; une ligne par action, puis la ligne de fin.
    template <typename Action>
    void PlaySteps(Scenario scenario, uint32_t frequencyHz, Action action)
    {
        PrintLine(BeginLine(scenario, MeasuredStage));
        StepDurations durations;
        TickType_t lastWake = xTaskGetTickCount();
        for (size_t step = 1; step <= StepsPerScenario; ++step)
        {
            vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(StepMilliseconds));
            const int64_t start = esp_timer_get_time();
            action(step);
            const auto microseconds = static_cast<uint32_t>(esp_timer_get_time() - start);
            durations.Add(microseconds);
            PrintLine(StepLine(scenario, MeasuredStage, step, microseconds));
        }
        PrintLine(EndLine(scenario, MeasuredStage, durations, 0)); // Wi-Fi coupé : aucun octet reçu
    }

    // S1 : un vote réel dessiné par `GfxScreen`, puis `RedrawHighlightedZone` en alternant les phases, comme `RetainingScreen` en partie.
    void PlayZoneBlink(uint32_t frequencyHz)
    {
        const TopBar topBar = TopBar::ForAccount("quiz_buzzer_02");
        const std::vector<std::string> choices{"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"};
        const ColoredText header{Title(Scenario::ZoneBlink) + " · " + MegahertzText(frequencyHz)};
        const MarkedZonesScreen vote{header, choices, BlinkingZone, std::nullopt, ColoredText{}, true, topBar.playerColor};
        gfxScreen.Display(topBar, vote);
        PlaySteps(Scenario::ZoneBlink, frequencyHz, [&vote](size_t step) { gfxScreen.RedrawHighlightedZone(vote, BlinkPhaseOfStep(step)); });
    }

    // S2 : une image entière copiée d'un tampon en PSRAM dans un autre, à chaque action ; la dalle n'est pas touchée.
    void PlayPsramWrite(uint32_t frequencyHz)
    {
        DrawBackdrop(lcd, Title(Scenario::PsramWrite), MegahertzText(frequencyHz), "768 000 octets copiés en PSRAM toutes les 500 ms, écran non touché");
        const PsramBuffer source = AllocatePsram(FrameBytes);
        const PsramBuffer target = AllocatePsram(FrameBytes);
        if (!source || !target)
        {
            PrintLine(ErrorLine(Scenario::PsramWrite, MeasuredStage, "no-psram"));
            return;
        }
        memset(source.get(), 0x5A, FrameBytes);
        PlaySteps(Scenario::PsramWrite, frequencyHz, [&source, &target](size_t) { memcpy(target.get(), source.get(), FrameBytes); });
    }

    // S3 : l'écran de fond préparé une fois dans un sprite de la taille de la dalle (16 bits, PSRAM), envoyé en entier à chaque action, comme la PR #308.
    void PlayFullScreenPush(uint32_t frequencyHz)
    {
        lgfx::LGFX_Sprite frame{&lcd};
        frame.setPsram(true);
        frame.setColorDepth(lcd.getColorDepth());
        if (!frame.createSprite(lcd.width(), lcd.height()))
        {
            PrintLine(ErrorLine(Scenario::FullScreenPush, MeasuredStage, "no-psram"));
            return;
        }
        DrawBackdrop(frame, Title(Scenario::FullScreenPush), MegahertzText(frequencyHz), "Image entière envoyée du sprite à la dalle toutes les 500 ms");
        frame.pushSprite(0, 0);
        PlaySteps(Scenario::FullScreenPush, frequencyHz, [&frame](size_t) { frame.pushSprite(0, 0); });
    }

    void Play(Scenario scenario, uint32_t frequencyHz)
    {
        switch (scenario)
        {
        case Scenario::ZoneBlink:
            PlayZoneBlink(frequencyHz);
            return;
        case Scenario::PsramWrite:
            PlayPsramWrite(frequencyHz);
            return;
        case Scenario::FullScreenPush:
            PlayFullScreenPush(frequencyHz);
            return;
        }
    }
}

// Toute la mesure d'une fréquence tient dans `setup()` : les trois scénarios, chacun après sa pause, puis le redémarrage sur la fréquence suivante, ou la fin.
void setup()
{
    Serial.begin(115200);
    pinMode(BasicBacklightPin, OUTPUT);
    digitalWrite(BasicBacklightPin, HIGH);

    const size_t index = FrequencyIndexAtBoot(esp_reset_reason() == ESP_RST_SW, retainedMarker, retainedIndex);
    retainedMarker = 0; // un redémarrage qui ne vient pas de la sonde (plantage, reset) repart de la première fréquence
    const uint32_t frequencyHz = PixelFrequenciesHz[index];
    lgfx::Bus_RGB::config_t bus = lcd._bus_instance.config();
    bus.freq_write = frequencyHz;
    lcd._bus_instance.config(bus);
    lcd.init();
    PrintLine(StartLine(frequencyHz));

    for (const Scenario scenario : Scenarios)
    {
        WaitForGo(scenario, frequencyHz);
        Play(scenario, frequencyHz);
    }

    const std::optional<size_t> next = NextFrequencyIndex(index);
    if (next)
    {
        retainedIndex = static_cast<uint32_t>(*next);
        retainedMarker = RetainedMarker;
        Serial.flush();
        esp_restart();
    }
    PrintLine(DoneLine());
    DrawBackdrop(lcd, "Fin de la mesure", "Toutes les fréquences sont mesurées", "Débrancher, puis reflasher le firmware normal (env esp32)");
}

void loop()
{
    delay(1000);
}
