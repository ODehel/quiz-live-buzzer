#include <Arduino.h>
#include <optional>
#include <string>
#include <WebSocketsClient.h>
#include <WiFi.h>
#ifdef BOARD_CROWPANEL_ADVANCE
#include <mbedtls/platform.h>
#endif
#if __has_include(<esp_mac.h>)
#include <esp_mac.h>
#else
#include <esp_system.h>
#endif
#include <vector>
#include "LcdRenderer.h"
#include "ArduinoGpioPinReader.h"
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
#include "AnimatorSequence.h"
#include "ArduinoRandomSource.h"
#include "ReactionDisplay.h"
#include "ReactionPlayer.h"
#include "Gt911TouchReader.h"
#include "TouchPanelProfile.h"
#include "ButtonPin.h"
#include "FirmwareVersion.h"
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
#include "LittleFsReactionDisplay.h"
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
#include "ArduinoWifiStation.h"
#include "StationConnection.h"
#include "EspRestarter.h"
#include "BluetoothConfiguration.h"
#include "BluetoothIdentity.h"
#include "BluetoothWindow.h"
#include "BuzzerName.h"
#include "ConfigurationMailbox.h"
#include "FreeRtosTaskLock.h"
#include "HeapProbe.h"
#include "NimbleBluetooth.h"
#include "PollingSleeper.h"
#include "PairingScreenDisplay.h"
#include "HubLocation.h"
#include "HubDiscovery.h"
#include "HubFollowingSleeper.h"
#include "HubRelocation.h"
#include "HubSearch.h"
#include "NetworkStartup.h"
#include "WiFiUdpDiscoverySocket.h"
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
// La configuration avec laquelle le buzzer joue (Wi-Fi, compte, empreinte du hub, personnage : US-FW-022 CA-8, US-FW-025 CA-4, US-FW-014 CA-9), lue dans la partition `nvs`.
// Remplie par `setup()` ; les réactions, le login et le WebSocket la lisent quand elle sert, après.
BuzzerConfiguration buzzerConfiguration;
// La réaction du personnage devant un résultat ou une élimination (US-FW-014) : contre la dalle, sous les deux décorateurs qui suivent, qui reçoivent l'écran suivant sans attendre sa fin.
#ifdef BOARD_CROWPANEL_ADVANCE
LittleFsReactionDisplay reactionDisplay{gfxScreen};
#else
// Le Basic n'a pas les images (CA-12).
NoReactionDisplay reactionDisplay;
#endif
ArduinoRandomSource arduinoRandomSource;
ReactionPlayer reactionPlayer{gfxScreen, gfxScreen, reactionDisplay, arduinoRandomSource, buzzerConfiguration.character};
// Les zones tactiles suivent l'affichage : actives seulement quand les propositions A–D sont à l'écran (CDC §8.2).
TappableZonesScreen tappableZonesScreen{reactionPlayer, PanelWidth, PanelHeight};
// Retient le dernier écran affiché, quel qu'en soit le producteur (message du hub ou feedback local), pour l'atténuer sous l'écran de coupure
// (US-FW-015 CA-2) ; `LcdRenderer` et `ScreenLocalFeedback` passent par lui, le refus du login (terminal) reste direct. Il retient aussi les propositions de la question,
// que `LcdRenderer` lui fait effacer (US-FW-013 CA-6).
RetainingScreen retainingScreen{tappableZonesScreen, reactionPlayer};
TouchZoneReader touchZoneReader{tappableZonesScreen.Zones()};
TouchButtonReader touchButtonReader{gt911, touchZoneReader};
// Le bandeau du haut visible, partagé : `LcdRenderer` l'écrit, `ScreenLocalFeedback` le lit (US-FW-009 CA-3).
VisibleTopBar visibleTopBar;
// L'état « ce buzzer a buzzé », partagé : `ScreenLocalFeedback` le pose à l'appui, `LcdRenderer` le lit à un `question_result` SPEED (US-FW-012 CA-7).
BuzzedState buzzedState;
ScreenLocalFeedback localFeedback{retainingScreen, visibleTopBar, retainingScreen, buzzedState};
WebSocketsClient client;
WebSocketPayloadSocketWriter payloadSocketWriter{client};
WebSocketMessageSender messageSender{MessageSerializer{}, client};
PhysicalButtonReader physicalButtonReader{pinBuzzReader};
BuzzerBehavior buzzerBehavior{messageSender, localFeedback};
LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
// Le hub trouvé sur le réseau (US-FW-023 CA-6), rempli par `setup()` ; le login et le WebSocket le lisent quand il sert, après.
FreeRtosTaskLock hubLocationLock;
HubLocation hubLocation{hubLocationLock};
// La borne de tout login, au démarrage comme en jeu (US-FW-005 CA-8) : au-delà, c'est un échec et le `POST` s'arrête, même celui d'un login abandonné.
constexpr unsigned long LOGIN_TIMEOUT_MS = 5000;
ArduinoClock arduinoClock;
ArduinoSleeper arduinoSleeper;
ArduinoHttpPoster arduinoHttpPoster{buzzerConfiguration.hubFingerprint, arduinoClock, arduinoSleeper, LOGIN_TIMEOUT_MS};
HttpTokenFetcher httpTokenFetcher{arduinoHttpPoster, buzzerConfiguration, hubLocation};
// Passe par `tappableZonesScreen` pour que les zones tactiles restent masquées sur l'écran de refus.
LoginOutcomeDisplay loginOutcomeDisplay{tappableZonesScreen};
// L'écran d'init passe aussi par `tappableZonesScreen` : zones masquées (US-FW-010 CA-1, CA-2).
InitScreenDisplay initScreenDisplay{tappableZonesScreen};
// Arrêt terminal du réseau (US-FW-006 CA-10) : ferme le client et fait que `loop()` ne fait plus rien. Une seule cause :
// un `401` ou un `400` au login d'une reconnexion (`LoginRefusalHalt`).
WebSocketConnectionCloser connectionCloser{client};
NetworkHalt networkHalt{connectionCloser};
LoginRefusalHalt loginRefusalHalt{loginOutcomeDisplay, networkHalt};
// Le login en jeu (à chaque ouverture du WebSocket après la première, au renouvellement) tourne dans une tâche, borné à 5 s depuis son lancement (US-FW-005 CA-8, CA-9) :
// `loop()` continue pendant ce temps. Le login de `setup()` reste bloquant (`TokenAcquisition`).
TaskAsyncLogin taskAsyncLogin{httpTokenFetcher};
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
WiFiHttpStream soundHttpStream{buzzerConfiguration.hubFingerprint};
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
WiFiHttpStream photoHttpStream{buzzerConfiguration.hubFingerprint};
PsramPhotoBuffer photoBuffer{PHOTO_MAX_BYTES};
PhotoLoader photoLoader{photoHttpStream, arduinoClock, acceptedTokenTracker, photoBuffer, gfxScreen, PHOTO_TIMEOUT_MS, PHOTO_MAX_BYTES};
HubMessageDispatcher hubMessageDispatcher{buzzerBehavior, soundLoop};
#else
// Pas de son sur le Basic : les broches du haut-parleur sont des lignes de sa dalle.
HubMessageDispatcher hubMessageDispatcher{buzzerBehavior};
#endif
ButtonPressDetector buttonPressDetector{debouncedPhysicalButtonReader, buzzerButtonPressTranslator};
ButtonPressDetector touchPressDetector{touchButtonReader, buzzerButtonPressTranslator};
// L'appairage Bluetooth (US-FW-024) : ouvert dès l'écran d'init, fermé au premier `auth_success`. Une écriture reçue par la tâche de NimBLE est déposée, puis traitée
// par la tâche principale, pendant les attentes de `setup()` (`PollingSleeper`) et à chaque tour de `loop()`, même arrêté (CA-11).
PreferencesConfigurationStorage configurationStorage;
ConfigurationStore configurationStore{configurationStorage};
FreeRtosTaskLock configurationMailboxLock;
ConfigurationMailbox configurationMailbox{configurationMailboxLock};
NimbleBluetooth nimbleBluetooth{configurationMailbox};
BluetoothWindow bluetoothWindow{nimbleBluetooth};
EspRestarter espRestarter;
BluetoothConfiguration bluetoothConfiguration{configurationMailbox, configurationStore, nimbleBluetooth, arduinoClock, espRestarter};
ConnectionEventHandler connectionEventHandler{hubMessageDispatcher, tokenSessionMessageSender, lcdRenderer, lcdRenderer, networkHalt, acceptedTokenTracker, bluetoothWindow};
WebSocketConnectionOpener webSocketConnectionOpener{client, hubLocation, buzzerConfiguration.hubFingerprint, "/ws"};
// Le hub est cherché par les mêmes demandes au démarrage (`hubDiscovery`, bloquant) et pendant une coupure (`hubRelocation`, un tour à la fois), jamais en même temps.
WiFiUdpDiscoverySocket discoverySocket;
HubSearch hubSearch{discoverySocket, arduinoClock};
HubRelocation hubRelocation{connectionEventHandler, connectionEventHandler, hubSearch, hubLocation, webSocketConnectionOpener, arduinoClock};
BuzzerEventTranslator buzzerEventTranslator{hubRelocation};
WebSocketEventListener webSocketEventListener{client, buzzerEventTranslator};
// Un tour de réseau : le WebSocket, la recherche du hub pendant une coupure, puis le login en vol (résultat, délai de 5 s).
SessionPollingNetworkLoop sessionPollingNetworkLoop{webSocketEventListener, hubRelocation};

constexpr unsigned long LOGIN_RETRY_DELAY_MS = 5000;
// US-FW-006 CA-8 : 5 s fixes entre deux tentatives de reconnexion (la bibliothèque rouvre toutes les 500 ms par défaut).
constexpr unsigned long RECONNECT_INTERVAL_MS = 5000;
PollingSleeper pollingSleeper{arduinoSleeper, bluetoothConfiguration};
#ifdef BOARD_CROWPANEL_ADVANCE
// L'attente du contrôleur (0x30) et du tactile (0x5D) au démarrage, 5 s au plus (décision #249). Logique dans `lib/board/`.
// Le GPIO 1 est la ligne INT du GT911 (`IO1_TP_INT`, schémas Elecrow V1.3 et V1.5).
constexpr int TouchInterruptPin = 1;
WireI2cDevice controllerDevice{WireBoardController::Address};
WireI2cDevice touchDevice{BoardTouch.i2cAddress};
ArduinoTouchInterruptLine touchInterruptLine{TouchInterruptPin};
BoardWakeUp boardWakeUp{controllerDevice, touchDevice, boardController, touchInterruptLine, arduinoClock, arduinoSleeper};
#endif
// Le démarrage jusqu'au hub (US-FW-022 CA-8, CA-9, CA-11 ; US-FW-023) : la configuration enregistrée, le Wi-Fi, la recherche du hub ; ou l'écran d'appairage seul. Logique dans `lib/startup/`.
// Le nom du buzzer (`BuzzOLive-XXXX`), lu dans sa MAC Bluetooth par `setup()` : le même dans l'annonce et à l'écran.
std::string buzzerName;
ArduinoWifiStation wifiStation;
PairingScreenDisplay pairingScreenDisplay{tappableZonesScreen, buzzerName};
StationConnection stationConnection{wifiStation, initScreenDisplay, pairingScreenDisplay, arduinoClock, pollingSleeper};
// Le login de `setup()` attend le Wi-Fi avant chaque essai, par `stationConnection`, et cherche le hub pendant l'attente entre deux essais (US-FW-023 CA-9).
HubFollowingSleeper loginRetrySleeper{pollingSleeper, hubSearch, hubLocation};
TokenAcquisition tokenAcquisition{httpTokenFetcher, stationConnection, loginRetrySleeper, LOGIN_RETRY_DELAY_MS};
// Séquence de `setup()` après le Wi-Fi (US-FW-005) et tour de `loop()` : leur logique vit dans `lib/startup/`, ici on les câble.
StartupSequence startupSequence{tokenAcquisition, loginOutcomeDisplay, tokenSessionMessageSender, webSocketConnectionOpener, RECONNECT_INTERVAL_MS};
// L'heure du tour est lue une fois et donnée à `reactionPlayer`, qui pose l'écran suivant à la fin d'une réaction (US-FW-014 CA-5), puis à `retainingScreen`, qui fait clignoter la zone en évidence (US-FW-016 CA-1 à CA-3).
AnimatorSequence screenAnimators{reactionPlayer, retainingScreen};
BuzzerLoop buzzerLoop{bluetoothConfiguration, startupSequence, networkHalt, sessionPollingNetworkLoop, buttonPressDetector, touchPressDetector, arduinoClock, screenAnimators};

HubDiscovery hubDiscovery{hubSearch, stationConnection, pollingSleeper};
NetworkStartup networkStartup{configurationStore, stationConnection, hubDiscovery, pairingScreenDisplay};
// Faux tant qu'aucune configuration valide n'est enregistrée : `loop()` ne sert alors que l'appairage, ni appui ni WebSocket.
bool isConfigured = false;

// `setup()` et `loop()` font la poignée de main TLS (RSA) du login et du WebSocket par-dessus leurs propres appels (US-FW-025) : 8 192 octets par défaut.
// Non mesurée, relevée au smoke test (`Stack left` de la ligne `TLS: connected`).
SET_LOOP_TASK_STACK_SIZE(12 * 1024);

void setup()
{
    // Avant tout `WiFi.begin` : le pilote Wi-Fi garde le Wi-Fi de la maison en RAM (`esp_wifi_set_storage(WIFI_STORAGE_RAM)` à son initialisation), jamais dans son espace de la partition `nvs` (US-FW-022 constat 18).
    WiFi.persistent(false);
    Serial.begin(115200);
    Serial.println(FirmwareVersionMessage().c_str());
    lcdRenderer.UseReactionRequests(reactionPlayer);
#ifdef BOARD_CROWPANEL_ADVANCE
    // Avant tout `WiFi.begin` aussi : la mémoire du Wi-Fi est en PSRAM (`boards/advance/platformio.ini`), ce qui interdit les tampons d'émission dynamiques qu'Arduino choisit sinon (US-FW-025 constat 10).
    WiFi.useStaticBuffers(true);
    // Avant toute connexion : la mémoire de mbedTLS en PSRAM. Une connexion TLS demande deux blocs d'environ 17 Ko d'un seul tenant, que la RAM interne n'a plus quand le Bluetooth et le Wi-Fi tournent ensemble (US-FW-025 constat 10).
    mbedtls_platform_set_calloc_free(ps_calloc, free);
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
        Serial.println("Sound files not mounted (run uploadfs): no system sound, no reaction of the character.");
#endif
    lcd.fillScreen(Palette::Background);
    LogHeap("boot-screen");
    initScreenDisplay.Show(); // avant toute attente réseau : il reste jusqu'au premier message rendu (US-FW-010 CA-1, CA-2)

    // Après la dalle et son premier écran, avant le Wi-Fi (US-FW-024 CA-1).
    MacAddress mac{};
    esp_read_mac(mac.data(), ESP_MAC_BT);
    buzzerName = BuzzerName(mac);
    nimbleBluetooth.Start(buzzerName, BluetoothIdentity(configurationStore.LoadAsSaved()));
    LogHeap("ble-on");

    // Bloquant (US-FW-005 CA-11), l'appairage servi pendant les attentes : le Wi-Fi, puis la recherche du hub, sans fin l'un et l'autre.
    const std::optional<JoinedNetwork> network = networkStartup.Run();
    if (!network)
    {
        Serial.println("No valid configuration: waiting for the pairing.");
        return;
    }
    LogHeap("wifi-and-hub");
    isConfigured = true;
    buzzerConfiguration = network->configuration;
    hubLocation.Set(network->hub);
    Serial.printf("Hub found at %s:%u.\n", network->hub.host.c_str(), static_cast<unsigned>(network->hub.port));
#ifdef BOARD_CROWPANEL_ADVANCE
    if (!soundTask.Start(soundLoop))
        Serial.println("Sound task did not start: the buzzer stays mute.");
    lcdRenderer.UsePhotoRequests(photoLoader);
#endif
    const StartupOutcome startupOutcome = startupSequence.Run();
    LogHeap("login-done");
    if (startupOutcome == StartupOutcome::Halted)
        Serial.println("Login refused by the hub (invalid credentials or malformed request). Startup halted.");
    else
        Serial.println("Login OK, opening the WebSocket.");
}

void loop()
{
    if (!isConfigured)
    {
        bluetoothConfiguration.Poll();
        return;
    }
    buzzerLoop.Tick();
#ifdef BOARD_CROWPANEL_ADVANCE
    photoLoader.Advance();
#endif
}