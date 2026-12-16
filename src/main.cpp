#include <Arduino.h>
#include <string>
#include <WebSocketsClient.h>
#include <WiFi.h>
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
#include "Backlight.h"
#include "WireBoardController.h"
#endif
#include "TouchButtonReader.h"
#include "ServerCredentials.h"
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
#include "secrets.h"
#include "Lgfx.h"
#include "GfxScreen.h"

// Taille de la dalle : celle du profil de la carte (`src/Lgfx.h`), source unique de la configuration LGFX et des zones tactiles (`TappableZonesScreen`).
constexpr int PanelWidth = BoardPanel.width;
constexpr int PanelHeight = BoardPanel.height;

LGFX lcd;

// Le tactile de la carte : celui de l'Advance quand l'env `esp32-advance` définit `BOARD_CROWPANEL_ADVANCE`, le Basic sinon (comme `BoardPanel`, `lib/rendering/BoardPanel.h`).
#ifdef BOARD_CROWPANEL_ADVANCE
constexpr const TouchPanelProfile &BoardTouch = TouchPanelProfiles::Advance;
// Le contrôleur de la carte (0x30) et son rétro-éclairage : le bus I²C qu'il ouvre est celui du tactile, ses broches sont écrites une seule fois, dans le profil.
WireBoardController boardController{BoardTouch.sdaPin, BoardTouch.sclPin};
Backlight backlight{boardController};
// Le bouton rouge sur le GPIO 44 (RX de l'UART0) : `pinBuzzReader.Begin()`, après `Serial.begin`, reprend la broche ; le port série ne fait plus qu'émettre.
constexpr int BoardButtonPin = ButtonPins::Advance;
#else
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
LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen};
ArduinoHttpPoster arduinoHttpPoster;
HttpTokenFetcher httpTokenFetcher{arduinoHttpPoster, "http://192.168.1.183:3000", ServerCredentials{HUB_USERNAME, HUB_PASSWORD}};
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
HubMessageDispatcher hubMessageDispatcher{buzzerBehavior};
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
TokenAcquisition tokenAcquisition{httpTokenFetcher, arduinoSleeper, LOGIN_RETRY_DELAY_MS};
WebSocketConnectionOpener webSocketConnectionOpener{client, "192.168.1.183", 3000, "/ws"};
// Séquence de `setup()` après le Wi-Fi (US-FW-005) et tour de `loop()` : leur logique vit dans `lib/startup/`, ici on les câble.
StartupSequence startupSequence{tokenAcquisition, loginOutcomeDisplay, tokenSessionMessageSender, webSocketConnectionOpener, RECONNECT_INTERVAL_MS};
// L'heure du tour est lue une fois et donnée à `retainingScreen`, l'animateur qui fait clignoter la zone en évidence (US-FW-016 CA-1 à CA-3).
BuzzerLoop buzzerLoop{startupSequence, networkHalt, sessionPollingNetworkLoop, buttonPressDetector, touchPressDetector, arduinoClock, retainingScreen};

void setup()
{
    Serial.begin(115200);
#ifdef BOARD_CROWPANEL_ADVANCE
    // Le bus avant le tactile : le GT911 de l'Advance (0x5D) est sur le même bus que le contrôleur (0x30). Un NACK du contrôleur n'arrête pas le démarrage (pas de réessai).
    boardController.Begin();
    if (!backlight.SwitchOn())
        Serial.println("Board controller (0x30) did not answer: the backlight stays off.");
#endif
    gt911.Begin();
    pinBuzzReader.Begin();
    webSocketEventListener.Begin();

#ifndef BOARD_CROWPANEL_ADVANCE
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH); // backlight dalle (GPIO2), Basic ; l'Advance l'allume par le contrôleur de la carte, plus haut
#endif
    lcd.init();            // pilote la dalle DIS07050H
    lcd.fillScreen(Palette::Background);
    initScreenDisplay.Show(); // avant toute attente réseau : il reste jusqu'au premier message rendu (US-FW-010 CA-1, CA-2)

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED)
        delay(500);
    if (startupSequence.Run() == StartupOutcome::Halted)
        Serial.println("Login refused by the hub (invalid credentials or malformed request). Startup halted.");
    else
        Serial.println("Login OK, opening the WebSocket.");
}

void loop()
{
    buzzerLoop.Tick();
}