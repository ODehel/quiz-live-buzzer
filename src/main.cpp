#include <Arduino.h>
#include <optional>
#include <string>
#include <WebSocketsClient.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <vector>
#include "LcdRenderer.h"
#include "ArduinoGpioPinReader.h"
#include "ReconnectionPolicy.h"
#include "WebSocketPayloadSocketWriter.h"
#include "WebSocketMessageSender.h"
#include "PhysicalButtonReader.h"
#include "DebouncedButtonReader.h"
#include "BuzzerBehavior.h"
#include "ScreenLocalFeedback.h"
#include "VisibleTopBar.h"
#include "BuzzedState.h"
#include "TokenSessionMessageSender.h"
#include "LoginRefusalHalt.h"
#include "NetworkHalt.h"
#include "WebSocketConnectionCloser.h"
#include "BuzzerButtonPressTranslator.h"
#include "HubMessageDispatcher.h"
#include "ButtonPressDetector.h"
#include "ConnectionEventHandler.h"
#include "AcceptedTokenTracker.h"
#include "BuzzerEventTranslator.h"
#include "WebSocketEventListener.h"
#include "TouchZoneReader.h"
#include "TappableZonesScreen.h"
#include "Palette.h"
#include "RetainingScreen.h"
#include "Gt911TouchReader.h"
#include "TouchPanelProfile.h"
#include "ButtonPin.h"
#ifdef BOARD_CROWPANEL_ADVANCE
#include "AdvanceLcd.h"
#include "ArduinoTouchInterruptLine.h"
#include "Backlight.h"
#include "BoardReadinessMessage.h"
#include "BoardWakeUp.h"
#include "WireBoardController.h"
#include "WireI2cDevice.h"
#include "AmplifiedSoundPlayer.h"
#include "BufferedSampleOutput.h"
#include "I2sSpeaker.h"
#include "LittleFsSoundFiles.h"
#include "JingleDownloader.h"
#include "PhotoLoader.h"
#include "SoundLoop.h"
#include "SoundQueue.h"
#include "SoundTask.h"
#include "SpeakerAmplifier.h"
#include "StreamingSoundPlayer.h"
#include "SystemSoundReader.h"
#include "PsramPhotoBuffer.h"
#include "WiFiHttpStream.h"
#else
#include "Lgfx.h"
#endif
#include "TouchButtonReader.h"
#include "ArduinoHttpPoster.h"
#include "ArduinoClock.h"
#include "TaskAsyncLogin.h"
#include "SessionPollingNetworkLoop.h"
#include "HttpTokenFetcher.h"
#include "ArduinoSleeper.h"
#include "TokenAcquisition.h"
#include "LoginOutcomeDisplay.h"
#include "InitScreenDisplay.h"
#include "StartupSequence.h"
#include "BuzzerLoop.h"
#include "WebSocketConnectionOpener.h"
#include "BuzzerConfiguration.h"
#include "ConfigurationStore.h"
#include "PreferencesConfigurationStorage.h"
#include "PowerOnButton.h"
#include "ArduinoWifiStation.h"
#include "StationConnection.h"
#include "StartupModeSelector.h"
#include "WiFiAccessPoint.h"
#include "EspRandomSource.h"
#include "ConfigurationScreenDisplay.h"
#include "ConfigurationModeEntry.h"
#include "EspRestarter.h"
#include "ConfigurationPage.h"
#include "ConfigurationPortal.h"
#include "GfxScreen.h"

// Taille de la dalle : celle du profil de la carte (`BoardPanel`), source unique de la configuration de l'écran et des zones tactiles (`TappableZonesScreen`).
constexpr int PanelWidth = BoardPanel.width;
constexpr int PanelHeight = BoardPanel.height;

// L'écran, le tactile et le bouton de la carte : ceux de l'Advance quand l'env `esp32-advance` (`boards/advance/platformio.ini`) définit `BOARD_CROWPANEL_ADVANCE`, le Basic sinon (comme `BoardPanel`, `lib/rendering/BoardPanel.h`).
#ifdef BOARD_CROWPANEL_ADVANCE
// Le pilote RGB de l'ESP-IDF et son bounce buffer : avec celui de LovyanGFX, l'image se décalait en jeu (décision #251).
AdvanceLcd lcd;
constexpr const TouchPanelProfile &BoardTouch = TouchPanelProfiles::Advance;
// Le contrôleur de la carte (0x30) et son rétro-éclairage : le bus I²C qu'il ouvre est celui du tactile, ses broches sont écrites une seule fois, dans le profil.
WireBoardController boardController{BoardTouch.sdaPin, BoardTouch.sclPin};
Backlight backlight{boardController};
// Le bouton rouge sur le GPIO 44 (RX de l'UART0) : `pinBuzzReader.Begin()`, après `Serial.begin`, reprend la broche ; le port série ne fait plus qu'émettre.
constexpr int BoardButtonPin = ButtonPins::Advance;
#else
LGFX lcd;
constexpr const TouchPanelProfile &BoardTouch = TouchPanelProfiles::Basic;
constexpr int BoardButtonPin = ButtonPins::Basic;
#endif
ArduinoGpioPinReader pinBuzzReader(BoardButtonPin);
Gt911TouchReader gt911{BoardTouch};
GfxScreen gfxScreen{lcd};
// Les zones tactiles suivent l'affichage : actives seulement quand les propositions A–D sont à l'écran (CDC §8.2).
TappableZonesScreen tappableZonesScreen{gfxScreen, PanelWidth, PanelHeight};
// Retient le dernier écran affiché, quel qu'en soit le producteur (message du hub ou feedback local), pour l'atténuer sous l'écran de coupure
// (US-FW-015 CA-2) ; `LcdRenderer` et `ScreenLocalFeedback` passent par lui, le refus du login (terminal) reste direct. Il retient aussi les propositions de la question,
// que `LcdRenderer` lui fait effacer (US-FW-013 CA-6).
RetainingScreen retainingScreen{tappableZonesScreen, gfxScreen};
TouchZoneReader touchZoneReader{tappableZonesScreen.Zones()};
TouchButtonReader touchButtonReader{gt911, touchZoneReader};
// Le bandeau du haut visible, partagé : `LcdRenderer` l'écrit, `ScreenLocalFeedback` le lit (US-FW-009 CA-3).
VisibleTopBar visibleTopBar;
// L'état « ce buzzer a buzzé », partagé : `ScreenLocalFeedback` le pose à l'appui, `LcdRenderer` le lit à un `question_result` SPEED (US-FW-012 CA-7).
BuzzedState buzzedState;
ScreenLocalFeedback localFeedback{retainingScreen, visibleTopBar, retainingScreen, buzzedState};
ReconnectionPolicy reconnectionPolicy;
WebSocketsClient client;
WebSocketPayloadSocketWriter payloadSocketWriter{client};
WebSocketMessageSender messageSender{MessageSerializer{}, client};
PhysicalButtonReader physicalButtonReader{pinBuzzReader};
BuzzerBehavior buzzerBehavior{messageSender, localFeedback};
LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
// La configuration avec laquelle le buzzer joue (Wi-Fi, hub, compte : US-FW-022 CA-8), lue dans la partition `nvs` par `setup()`. Seule source de l'adresse du hub
// et du compte : le login et le WebSocket la lisent quand ils servent, après `setup()`.
BuzzerConfiguration buzzerConfiguration;
ArduinoHttpPoster arduinoHttpPoster;
HttpTokenFetcher httpTokenFetcher{arduinoHttpPoster, buzzerConfiguration};
// Passe par `tappableZonesScreen` pour que les zones tactiles restent masquées sur l'écran de refus.
LoginOutcomeDisplay loginOutcomeDisplay{tappableZonesScreen};
// L'écran d'init passe aussi par `tappableZonesScreen` : zones masquées (US-FW-010 CA-1, CA-2).
InitScreenDisplay initScreenDisplay{tappableZonesScreen};
// Arrêt terminal du réseau (US-FW-006 CA-10) : ferme le client et fait que `loop()` ne fait plus rien. Deux causes, un
// seul mécanisme : l'élimination (`ConnectionEventHandler`) et un `401` au login d'une reconnexion (`LoginRefusalHalt`).
WebSocketConnectionCloser connectionCloser{client};
NetworkHalt networkHalt{connectionCloser};
LoginRefusalHalt loginRefusalHalt{loginOutcomeDisplay, networkHalt};
// Le login en jeu (à l'ouverture du WebSocket, au renouvellement) tourne dans une tâche, borné à 5 s depuis son lancement (US-FW-005 CA-8, CA-9) :
// `loop()` continue pendant ce temps. Le login de `setup()` reste bloquant (`TokenAcquisition`).
constexpr unsigned long LOGIN_TIMEOUT_MS = 5000;
TaskAsyncLogin taskAsyncLogin{httpTokenFetcher};
ArduinoClock arduinoClock;
// Le bouton rouge seul est filtré contre les rebonds (US-FW-001 CA-9) ; le tactile ne l'est pas.
DebouncedButtonReader debouncedPhysicalButtonReader{physicalButtonReader, arduinoClock};
// Le jeton accepté par le hub (US-FW-021 CA-12, constat 11) : alimenté par le sender (jeton envoyé) et le gestionnaire de connexion (ouverture, `auth_success`).
AcceptedTokenTracker acceptedTokenTracker;
TokenSessionMessageSender tokenSessionMessageSender{payloadSocketWriter, MessageSerializer{}, taskAsyncLogin, arduinoClock, LOGIN_TIMEOUT_MS, loginRefusalHalt, acceptedTokenTracker};
BuzzerButtonPressTranslator buzzerButtonPressTranslator{buzzerBehavior};
#ifdef BOARD_CROWPANEL_ADVANCE
// Le son d'une `url`, jingle ou son d'une question (US-FW-021 CA-1, CA-7, CA-12, CA-13) : du hub au haut-parleur, ampli allumé le temps du son ;
// un son système (CA-11) : de son fichier de la partition `spiffs` au même haut-parleur.
constexpr unsigned long SOUND_TIMEOUT_MS = 10000; // sans premier son, ou sans octet une fois le son commencé (CA-8)
WiFiHttpStream soundHttpStream;
I2sSpeaker speaker;
BufferedSampleOutput sampleOutput{speaker, arduinoClock};
JingleDownloader jingleDownloader{soundHttpStream, arduinoClock, acceptedTokenTracker, sampleOutput, SOUND_TIMEOUT_MS};
LittleFsSoundFiles soundFiles;
SystemSoundReader systemSoundReader{soundFiles, sampleOutput};
StreamingSoundPlayer streamingSoundPlayer{jingleDownloader, systemSoundReader, sampleOutput};
SpeakerAmplifier speakerAmplifier{boardController};
AmplifiedSoundPlayer amplifiedSoundPlayer{streamingSoundPlayer, speakerAmplifier, arduinoClock};
SoundQueue soundQueue{amplifiedSoundPlayer};
SoundLoop soundLoop{streamingSoundPlayer, soundQueue, amplifiedSoundPlayer};
SoundTask soundTask;
// La photo d'une question (US-FW-020 CA-3, CA-8, CA-9) : téléchargée en PSRAM sans bloquer `loop()`, puis dessinée d'un coup sous le bandeau du haut. Un fichier de plus de 1 Mo, ou 10 s sans photo, laissent l'attente « Question N ».
constexpr unsigned long PHOTO_TIMEOUT_MS = 10000;
constexpr size_t PHOTO_MAX_BYTES = 1024 * 1024;
WiFiHttpStream photoHttpStream;
PsramPhotoBuffer photoBuffer{PHOTO_MAX_BYTES};
PhotoLoader photoLoader{photoHttpStream, arduinoClock, acceptedTokenTracker, photoBuffer, gfxScreen, PHOTO_TIMEOUT_MS, PHOTO_MAX_BYTES};
HubMessageDispatcher hubMessageDispatcher{buzzerBehavior, soundLoop};
#else
// Pas de son sur le Basic : les broches du haut-parleur sont des lignes de sa dalle.
HubMessageDispatcher hubMessageDispatcher{buzzerBehavior};
#endif
ButtonPressDetector buttonPressDetector{debouncedPhysicalButtonReader, buzzerButtonPressTranslator};
ButtonPressDetector touchPressDetector{touchButtonReader, buzzerButtonPressTranslator};
ConnectionEventHandler connectionEventHandler{reconnectionPolicy, hubMessageDispatcher, tokenSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, acceptedTokenTracker};
BuzzerEventTranslator buzzerEventTranslator{connectionEventHandler};
WebSocketEventListener webSocketEventListener{client, buzzerEventTranslator};
// Un tour de réseau : le WebSocket, puis le login en vol (résultat, délai de 5 s).
SessionPollingNetworkLoop sessionPollingNetworkLoop{webSocketEventListener, connectionEventHandler};

constexpr unsigned long LOGIN_RETRY_DELAY_MS = 5000;
// US-FW-006 CA-8 : 5 s fixes entre deux tentatives de reconnexion (la bibliothèque rouvre toutes les 500 ms par défaut).
constexpr unsigned long RECONNECT_INTERVAL_MS = 5000;
ArduinoSleeper arduinoSleeper;
#ifdef BOARD_CROWPANEL_ADVANCE
// L'attente du contrôleur (0x30) et du tactile (0x5D) au démarrage, 5 s au plus (décision #249). Logique dans `lib/board/`.
// Le GPIO 1 est la ligne INT du GT911 (`IO1_TP_INT`, schémas Elecrow V1.3 et V1.5).
constexpr int TouchInterruptPin = 1;
WireI2cDevice controllerDevice{WireBoardController::Address};
WireI2cDevice touchDevice{BoardTouch.i2cAddress};
ArduinoTouchInterruptLine touchInterruptLine{TouchInterruptPin};
BoardWakeUp boardWakeUp{controllerDevice, touchDevice, boardController, touchInterruptLine, arduinoClock, arduinoSleeper};
#endif
TokenAcquisition tokenAcquisition{httpTokenFetcher, arduinoSleeper, LOGIN_RETRY_DELAY_MS};
WebSocketConnectionOpener webSocketConnectionOpener{client, buzzerConfiguration, "/ws"};
// Séquence de `setup()` après le Wi-Fi (US-FW-005) et tour de `loop()` : leur logique vit dans `lib/startup/`, ici on les câble.
StartupSequence startupSequence{tokenAcquisition, loginOutcomeDisplay, tokenSessionMessageSender, webSocketConnectionOpener, RECONNECT_INTERVAL_MS};
// L'heure du tour est lue une fois et donnée à `retainingScreen`, l'animateur qui fait clignoter la zone en évidence (US-FW-016 CA-1 à CA-3).
BuzzerLoop buzzerLoop{startupSequence, networkHalt, sessionPollingNetworkLoop, buttonPressDetector, touchPressDetector, arduinoClock, retainingScreen};

// Le choix du démarrage (US-FW-022 CA-8 à CA-11) : la configuration enregistrée, le bouton rouge tenu à l'allumage, le Wi-Fi connecté en 30 s. Logique dans `lib/startup/`.
PreferencesConfigurationStorage configurationStorage;
ConfigurationStore configurationStore{configurationStorage};
PowerOnButton powerOnButton{pinBuzzReader, arduinoSleeper};
ArduinoWifiStation wifiStation;
StationConnection stationConnection{wifiStation, arduinoClock, arduinoSleeper};
StartupModeSelector startupModeSelector{configurationStore, powerOnButton, stationConnection};
// Le mode configuration (CA-12, CA-13) : point d'accès, D6 par `tappableZonesScreen` (zones masquées, CA-3), portail captif et page ; redémarrage 2 s après l'enregistrement (CA-16).
WiFiAccessPoint wifiAccessPoint;
EspRandomSource espRandomSource;
ConfigurationScreenDisplay configurationScreenDisplay{tappableZonesScreen};
ConfigurationModeEntry configurationModeEntry{wifiAccessPoint, espRandomSource, configurationScreenDisplay};
EspRestarter espRestarter;
ConfigurationPage configurationPage{configurationStore, arduinoClock, espRestarter};
ConfigurationPortal configurationPortal{configurationPage};
// Vrai une fois en mode configuration : `loop()` ne sert que le portail et la page, ni appui ni WebSocket (CA-4).
bool configurationMode = false;

// Entre en mode configuration (CA-12) : la station coupée et la radio allumée en point d'accès avant le tirage du mot de passe (`esp_random` n'est vraiment
// aléatoire que radio allumée), puis le point d'accès, D6 et le portail.
void EnterConfigurationMode()
{
    configurationMode = true;
    WiFi.mode(WIFI_AP);
    MacAddress mac{};
    // Lue dans le pilote : avec Arduino 3.3.9, `WiFi.softAPmacAddress` lit une copie remplie plus tard, à l'événement du démarrage, donc parfois encore à zéro ici (deux buzzers auraient le même nom).
    esp_wifi_get_mac(WIFI_IF_AP, mac.data());
    configurationModeEntry.Enter(mac);
    configurationPortal.Begin();
    // La MAC lue par le point d'accès, pour comparer au contrôle à la main ses 4 derniers chiffres au nom `BuzzOLive-XXXX` (constat 17).
    Serial.printf("Configuration mode: access point MAC %02X:%02X:%02X:%02X:%02X:%02X.\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.println("Configuration mode: access point and configuration page open.");
}

void setup()
{
    // Avant tout `WiFi.begin` et `WiFi.softAP` : le pilote Wi-Fi garde ses réglages en RAM (`esp_wifi_set_storage(WIFI_STORAGE_RAM)` à son initialisation),
    // jamais dans son espace de la partition `nvs` : ni le Wi-Fi de la maison, ni le nom et le mot de passe du point d'accès (US-FW-022 CA-12, constat 18).
    WiFi.persistent(false);
    Serial.begin(115200);
#ifdef BOARD_CROWPANEL_ADVANCE
    // La veille du Wi-Fi, active par défaut, retarde les paquets : ni le son en flux ni les appuis ne l'attendent (décision #253). Retenu jusqu'au démarrage de la station.
    WiFi.setSleep(false);
    // Le bus d'abord : le GT911 de l'Advance (0x5D) est sur le même que le contrôleur (0x30). Puis l'attente des deux puces (décision #249), avant le rétro-éclairage et le tactile.
    // Une puce muette n'arrête pas le démarrage : l'écran peut rester noir, le tactile muet.
    boardController.Begin();
    Serial.println(BoardReadinessMessage(boardWakeUp.WaitUntilReady()).c_str());
    if (!backlight.SwitchOn())
        Serial.println("Board controller (0x30) did not answer: the backlight stays off.");
    speakerAmplifier.SwitchOff(); // un redémarrage pendant un son l'aurait laissé allumé
#endif
    gt911.Begin();
    pinBuzzReader.Begin();
    webSocketEventListener.Begin();

#ifndef BOARD_CROWPANEL_ADVANCE
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH); // backlight dalle (GPIO2), Basic ; l'Advance l'allume par le contrôleur de la carte, plus haut
#endif
    // Un pilote de dalle qui ne démarre pas n'arrête pas le démarrage : sur l'Advance, l'écran reste vide, comme pour ses puces muettes (décision #249) ; sur le Basic, le dessin qui suit n'est pas protégé (US-FW-005).
    if (!lcd.init())
        Serial.println("Panel driver did not start: the screen stays blank.");
#ifdef BOARD_CROWPANEL_ADVANCE
    // Après la dalle : si la RAM interne manquait, c'est le son qui s'en passerait, pas l'écran.
    if (!speaker.Begin())
        Serial.println("Speaker driver did not start: the buzzer stays mute.");
    if (soundFiles.Begin())
        Serial.println("Sound files mounted.");
    else
        Serial.println("Sound files not mounted (run uploadfs): the system sounds stay mute.");
#endif
    lcd.fillScreen(Palette::Background);
    initScreenDisplay.Show(); // avant toute attente réseau : il reste jusqu'au premier message rendu (US-FW-010 CA-1, CA-2)

    // Bloquant (US-FW-005 CA-11) : la configuration lue, le bouton lu une fois, le Wi-Fi attendu 30 s au plus ; l'écran d'init reste pendant ce temps.
    const std::optional<BuzzerConfiguration> configuration = startupModeSelector.ConfigurationToPlay();
    if (!configuration)
    {
        EnterConfigurationMode();
        return;
    }
    buzzerConfiguration = *configuration;
#ifdef BOARD_CROWPANEL_ADVANCE
    if (!soundTask.Start(soundLoop))
        Serial.println("Sound task did not start: the buzzer stays mute.");
    lcdRenderer.UsePhotoRequests(photoLoader);
#endif
    if (startupSequence.Run() == StartupOutcome::Halted)
        Serial.println("Login refused by the hub (invalid credentials or malformed request). Startup halted.");
    else
        Serial.println("Login OK, opening the WebSocket.");
}

void loop()
{
    if (configurationMode)
    {
        configurationPortal.HandleRequests();
        configurationPage.Poll();
        return;
    }
    buzzerLoop.Tick();
#ifdef BOARD_CROWPANEL_ADVANCE
    photoLoader.Advance();
#endif
}