# US-FW-006 — Se reconnecter jusqu'au retour du hub

- **Couche** : logique
- **Statut** : Partielle, réécrite le 2026-12-28 (décision #264, qui rouvre la #49 : le mode Éliminé et le compteur d'échecs sont retirés, le nom du fichier est gardé pour les liens). La logique est tenue par des tests natifs ; l'intervalle et le retour après une panne de plus de 2 minutes sont constatés sur l'Advance (smoke du 2026-12-29, 20/20) ; la fermeture du client sur `401` vit dans `src/` et reste à constater ; CA-12 (hub muet, décision #265) : réglage testé, coupure et reconnexion constatées sur l'Advance (smoke du 2026-12-29, relais TCP gelé, 18 assertions sur 19 et 4 observations sur 4)
- **Dépend du hub** : US-009 (codes de fermeture), US-019 (`game_resumed`)

## User story

> **En tant que** joueur,
> **quand** mon buzzer perd la connexion au hub en cours de partie,
> **alors** il tente de se reconnecter seul, aussi longtemps qu'il le faut, et je rejoue dès que le hub est revenu, sans redémarrer le buzzer.

## Périmètre

Du premier `auth_success` à l'extinction du buzzer :

1. une **tentative de reconnexion** est une ouverture du WebSocket vers le hub qui doit aboutir à un `auth_success` ; elle échoue si le hub est injoignable (hub arrêté, Wi-Fi coupé) ou si la connexion se ferme avant `auth_success`, quel que soit le code de fermeture (4001 à 4006) ;
2. après un échec, le buzzer **réessaie**, toutes les **5 s**, **sans limite** : aucun nombre d'échecs ne le retire du jeu ;
3. l'`auth_success` d'une reconnexion rend le buzzer au jeu : les messages du hub et les appuis comptent de nouveau ;
4. un `401` ou un `400` au login pendant une reconnexion **arrête** le buzzer jusqu'au redémarrage : c'est le seul arrêt.

**Hors périmètre** :

- les écrans « Connexion perdue / Reconnexion… » et « Connexion refusée » : US-FW-015 ;
- le token frais demandé à chaque connexion après la première, `auth` et le login du démarrage : US-FW-005 CA-9 ; `auth_refresh`, `token_expiring_soon` et `token_expired` : US-FW-007 ;
- l'écran affiché par `game_resumed` : US-FW-010 ; le contenu de `game_resumed` : US-019 du hub ;
- les appuis ignorés et le mode conservé pendant la coupure : US-FW-015 CA-4.

## Critères d'acceptance

Tous les CA sont de la couche **logique**. « Preuve » dit ce qui établit le CA (`constat` : lecture du code, sans test natif). Les tests ne portent pas de numéro de CA : la correspondance se fait par leur nom. Les numéros retirés ne sont pas réattribués.

| # | Étiquette | Critère | Résultat attendu | Preuve | Statut |
|---|---|---|---|---|---|
| CA-1 | logique | La connexion se ferme avant le premier `auth_success` | Ce n'est pas une coupure : aucun écran de coupure, appuis inchangés ; le buzzer réessaie (CDC §5, §9) | `test_connection` (`NoLinkLostScreenBeforeTheFirstAuthSuccess`, `AConnectionLostBeforeTheFirstAuthSuccessLeavesThePressesHeard`) ; mutation : garde `isLinkEstablished` retirée, tuée | Implémenté, testé |
| CA-2 | logique | *Retiré (décision #264)* | Le compteur d'échecs n'existe plus | sans objet | **Retiré** |
| CA-3 | logique | *Retiré (décision #264)* | Le mode Éliminé au 3ᵉ échec n'existe plus | sans objet | **Retiré** |
| CA-4 | logique | *Retiré (décision #264)* | Aucun état terminal ne suit une coupure | sans objet | **Retiré** |
| CA-5 | logique | Une tentative de reconnexion échoue : connexion jamais ouverte, ou fermée avant `auth_success` avec n'importe quel code (4001 token invalide, 4002 token expiré, 4003 délai d'authentification, 4004 session remplacée, 4005 serveur plein, 4006 limite de tentatives) | **Rien ne change** : ni l'écran, ni le mode, ni l'intervalle (CA-8). Le code de fermeture n'est pas lu | `test_connection` (`LinkLostIsShownOnceHoweverManyAttemptsFail`, `BuzzerEventTranslatorTest.DisconnectionTriggersConnectionLost`) ; mutation : `isLinkEstablished` jamais remis à faux, tuée | Implémenté, testé |
| CA-6 | logique | Le buzzer perd la connexion **établie** (après un `auth_success`) | La coupure commence, une seule fois jusqu'au prochain `auth_success` : écran de coupure (US-FW-015 CA-1), appuis ignorés (US-FW-015 CA-4), file des sons vidée (US-FW-021 CA-6). Chaque nouvelle perte après un `auth_success` est une nouvelle coupure | `test_connection` (`LinkLostIsShownAtTheLossOfTheEstablishedConnection`, `EachNewLossAfterAnAuthSuccessShowsLinkLostAgain`) ; mutation : `isLinkEstablished` jamais posé, tuée | Implémenté, testé |
| CA-7 | logique | Le hub reste absent longtemps (arrêté, Wi-Fi coupé), puis revient **à la même adresse** | Le buzzer se reconnecte **seul**, sans redémarrage, quel que soit le nombre d'échecs : à l'`auth_success`, le buzzer est Inerte (US-FW-015 CA-7) ; un message du hub l'arme de nouveau et un appui part | `test_connection` (`ABuzzerWhoseHubStayedAwayForLongPlaysAgainOnceItIsBack`) ; la chaîne réelle : smoke test | Implémenté, testé pour la logique ; à constater sur l'Advance |
| CA-8 | logique | Le buzzer enchaîne des tentatives de reconnexion | **5 s** entre la fin d'une tentative et la suivante, fixes, **sans limite** ni recul : 12 par minute au plus, sous la limite du hub (15 par minute et par adresse, 4006). Chaque connexion ouverte redemande un token, sauf la première depuis le démarrage (US-FW-005 CA-9). Un `connect()` vers un hôte muet bloque jusqu'à 5 s (plus 5 s de poignée de main TLS) : le retour prend en général 5 à 10 s | constat (`src/main.cpp`, `RECONNECT_INTERVAL_MS`) ; le délai vit dans la bibliothèque, pas de test natif | Implémenté, **constaté sur l'Advance** (smoke du 2026-12-29) : hub arrêté sur un PC Windows, un essai toutes les 10,0 s (13 en 140 s), soit l'attente de 5 s et, déduit, un `connect()` sans réponse de 5 s ; buzzer revenu 4,3 s et 3,3 s après que le hub répond |
| CA-9 | logique | *Retiré (décision #264)* | Le silence total du mode Éliminé n'existe plus ; pendant la coupure, les appuis sont ignorés par US-FW-015 CA-4 | sans objet | **Retiré** |
| CA-10 | logique | Le réseau est arrêté par un refus du login (CA-11) | Plus aucune activité réseau : plus de tentative, de `POST /api/v1/token` ni d'`auth`. Le client est fermé une seule fois, et cette fermeture voulue n'est pas une coupure. Seul un redémarrage physique reprend la séquence de US-FW-005. Une coupure n'arrête **jamais** le réseau | `test_connection` (`NetworkHaltTest.*`, `ClosingTheConnectionToHaltTheNetworkIsNotALossOfTheLink`, `NoLinkLostScreenReplacesTheRefusalOfAHaltedNetwork`) ; mutation : garde `IsHalted` retirée, tuée ; arrêt de `loop()` : `test_startup` (`StartupAndLoopTest.TheLoopDoesNothingOnceTheNetworkIsHalted`) ; fermeture réelle : constat (`src/WebSocketConnectionCloser.cpp`) | Implémenté, testé pour la logique |
| CA-11 | logique | Le login redemandé pour une reconnexion est refusé (`401`, identifiants changés côté hub : US-003 CA-8) ou rejeté (`400`, corps mal formé, décision #211) | **Arrêt**, comme au démarrage (US-FW-005 CA-5) : aucun `auth`, plus d'appui, plus de tentative, écran « Connexion refusée » (US-FW-015 CA-10), jusqu'au redémarrage. Un autre échec du login (réseau, `429`, `5xx`) garde la règle de US-FW-005 CA-9 : `auth` part avec le dernier token | `test_session` (`SendsNoAuthAndReportsTheRefusalWhenTheLoginIsRefused`, `SendsNoAuthAndReportsTheRefusalWhenTheLoginIsRejected`, `ClosesTheConnectionWhenTheLoginIsRefused`, `HaltsTheNetworkAndShowsTheRefusalScreenWhenTheLoginIsRefused`) ; `test_connection` (`LoginRefusedDuringAReconnectionClosesTheConnection`) ; `test_startup` (`LoopAfterARefusedLoginTest.DoesNothingWhetherOrNotTheNetworkIsHalted`) | Implémenté, testé pour la logique ; écran et arrêt constatés sur la dalle (2026-11-23, 2026-11-26), fermeture vue côté hub non constatée |
| CA-12 | logique | Le hub se tait sans fermer la connexion (PC mis en veille, débranché ou sorti du Wi-Fi) | Environ **21 s** après (seuils stricts et latence de `loop()`) le début du silence, la connexion est fermée par le buzzer : c'est une perte comme au CA-6 (écran de coupure, appuis ignorés), puis la reconnexion des CA-7 et CA-8. Un ping part toutes les **15 s**, le pong est attendu sous **3 s**, la coupure suit le **2ᵉ** oubli de suite ; le hub (`ws`) répond seul aux pings | `test_startup` (`StartupAndLoopTest.SetsTheProductionHeartbeatBeforeOpeningTheWebSocket`, sur les valeurs de production `{15000, 3000, 2}`, `StartupAndLoopTest.ShowsTheRefusalAndDoesNotOpenTheWebSocketWhenTheCredentialsAreRefusedAtOnce` et ses trois jumeaux) ; mutations : ordre inversé avec `Open()`, chacune des trois valeurs changée, valeurs échangées, réglage avant le login, tuées ; la coupure et l'événement `DISCONNECTED` : lecture de `WebSockets` (`08292d6`), `enableHeartbeat` dans `src/WebSocketConnectionOpener.cpp` sans test natif | Implémenté, testé pour le réglage ; **constaté sur l'Advance** (smoke du 2026-12-29, relais TCP gelé devant le hub) : silence commencé 8,0 s après le dernier ping, coupure par le buzzer 12,2 s plus tard (attendu entre 6 s, deux oublis de 3 s, et environ 21 s, selon la phase du silence : 7 + 3 + 3 s ici), trois essais de reconnexion pendant le silence, retour 4,9 s après la reprise du relais (donc la reconnexion tient après une coupure par heartbeat), buzz reparti ; aucune fausse coupure en 60 s de calme. Non joués : un vrai PC en veille, le Wi-Fi coupé |
| CA-13 | logique | Pendant une coupure, le hub revient **à une autre adresse ou sur un autre port** (la box a changé l'adresse du PC) | Le buzzer le retrouve et s'y reconnecte **seul**, sans redémarrage ni appairage : il le cherche pendant la coupure (US-FW-023 CA-8). L'écran de coupure ne change pas pendant la recherche ; la suite est celle d'une reconnexion ordinaire (CA-7) | `test_hub_relocation` (US-FW-023 CA-8), dont `PassesEveryEventOnToTheConnection` (écran, appuis et login inchangés) ; réouverture réelle : `src/WebSocketConnectionOpener.cpp`, sans test natif | Implémenté, testé pour la logique ; **à constater sur l'Advance** |

## Constats reportés

Rien de ce qui suit n'est un CA : ces constats sont consignés dans `DEBTS.md`.

- **Hub revenu à une autre adresse** : soldé par CA-13 (décision #274, remplace le choix de la #264). Le hub qui bouge pendant les réessais du login du démarrage est soldé par US-FW-023 CA-9 (décision #275).
- **Deux buzzers sur le même compte** : le hub ferme l'ancien en `4004` ; chacun se reconnecte et chasse l'autre, sans fin depuis la décision #264.
- **Hub redémarré pendant une question** : il ne rejoue pas la question qu'il n'a pas ouverte lui-même (lu dans `default-game-pilot.ts`, `replayedOpenQuestion`) ; le buzzer attend que le maître du jeu la relance.
- **Message de jeu avant `auth_success` après une reconnexion** : le firmware n'a pas d'état « authentifié » par connexion ; le hub n'envoie rien à un client non authentifié (US-009 CA-22). Décision #47 inchangée.
- **Reconnexion du Wi-Fi** : supposée assurée par la pile Wi-Fi de l'ESP32, non constatée Wi-Fi coupé.

## Sources

CDC §4.4, §5, §6, §9 ; `lib/connection/` (`ConnectionEventHandler`, `BuzzerEventTranslator`, `NetworkHalt`, `ConnectionCloser`), `lib/session/` (`TokenSessionMessageSender`, `LoginRefusalHalt`), `src/main.cpp`, `src/WebSocketEventListener.*`, `src/WebSocketConnectionCloser.*`, `lib/connection/HubRelocation.h` ; `test/test_hub_relocation`, `test/test_connection`, `test/test_session`, `test/test_startup` ; US-009 (CA-7 à CA-13, CA-22) et US-019 (CA-16 à CA-20) du hub ; décisions #45 à #49, #211, #264, #265, #274 ; l'historique des preuves du mode Éliminé : `docs/sessions/2026-11-23-2337.md` et l'historique git de ce fichier.
