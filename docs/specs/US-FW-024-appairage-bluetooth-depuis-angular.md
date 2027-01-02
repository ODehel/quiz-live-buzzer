# US-FW-024 — Appairage Bluetooth depuis Angular

- **Couche** : logique (`lib/config/`, `lib/startup/`), adaptateur (`src/`, Bluetooth basse consommation) et rendu (écran d'appairage)
- **Statut** : **CA-1 à CA-11 tenus depuis le 2026-12-26** (tranche 5, `feat(config): pair the buzzer over Bluetooth from Angular`, décision #262 ; CA-5 réécrit le 2027-01-02 pour une écriture de plus de 512 octets, décision #284) ; **constatés sur l'Advance** depuis Chrome (smoke test du 2026-12-27, 40 sur 40), sauf le retour de l'écran d'init sans redémarrage (CA-9) et le `400` (CA-2, CA-11) ; le Basic n'est que compilé. Rédigée le 2026-12-19 (décision #239) ; tranche 1 le 2026-12-20 (essai de flash, décision #242 : la pile tient, contrôle à la main sur le Basic) ; tranche 3 le 2026-12-20 (logique dormante, décision #243).
- **Dépend du hub** : non (l'adresse du hub vient de US-FW-023). **Dépend d'Angular** : un écran « Buzzers › Ajouter » qui écrit par Web Bluetooth (corps de la PR, « À reporter dans quiz-live-angular »).

## User story

> **En tant que** personne qui emprunte les buzzers, avec le hub et l'application Angular sur **mon** PC, resté sur le Wi-Fi de **ma** box,
> **quand** j'allume les buzzers et qu'ils ne trouvent pas de hub,
> **alors** dans Angular je tape **une fois** le nom et le mot de passe de mon Wi-Fi, puis je choisis chaque buzzer dans la liste Bluetooth du navigateur : il reçoit le Wi-Fi, redémarre et trouve le hub seul, **sans portail ni QR ni dix saisies**.
>
> **Et** le propriétaire (Olivier) donne à un buzzer neuf son compte `quiz_buzzer_NN` par le même écran, dans un volet « Compte » replié.

## Choix d'Olivier (2026-12-19, décision #239)

- Le PC du hub et d'Angular **reste sur le Wi-Fi de la maison** : routeur de voyage écarté.
- Les buzzers apprennent le Wi-Fi par **Bluetooth depuis Angular** (Web Bluetooth) ; écartés : appli EspTouch d'Espressif, WPS de la box avec partage entre buzzers, page au téléphone avec partage. Rouvre le « ni BLE » de la décision #231 pour une raison nouvelle : Angular, que l'emprunteur utilise déjà, devient le seul outil, et il connaît le Wi-Fi saisi une fois pour dix buzzers.
- Angular transmet **le Wi-Fi seul** ; le compte reste celui réglé par Olivier, sauf le volet **« Compte » facultatif** pour un buzzer neuf (la page disparaissant, il n'y a plus d'autre chemin).
- Le buzzer est **visible en Bluetooth tant qu'il n'a pas de hub** (de l'allumage au premier `auth_success`), éteint ensuite : la radio reste au Wi-Fi pendant la partie.
- **Aucun code d'appairage** : tout navigateur proche peut écrire le Wi-Fi d'un buzzer sans hub (constat 4).
- La **page au téléphone** (point d'accès, portail captif, QR de D6 : US-FW-022 CA-1 à CA-6, CA-12 à CA-16) est **supprimée si la pile Bluetooth tient** dans la flash (tranche 1).

## Périmètre

1. la **visibilité** Bluetooth : nom annoncé, fenêtre (CA-1, CA-2) ;
2. l'**identité** lue par Angular (CA-3) ;
3. l'**écriture** du Wi-Fi, et du compte s'il est donné, sa validation et son enregistrement (CA-4 à CA-7) ;
4. l'**écran d'appairage**, qui remplace D6 (CA-8, CA-9) ;
5. la **suppression** de la page au téléphone (CA-10).

**Hors périmètre** : l'écran Angular (dépôt `quiz-live-angular`) ; la découverte du hub (US-FW-023) ; le chiffrement (constat 4).

## Contrat Bluetooth (choix de Claude, constats reportés d'office : démarrage, hors partie jouée)

- **Nom** : `BuzzOLive-XXXX`, XXXX = les 4 derniers chiffres hexadécimaux, en majuscules, de l'adresse MAC **Bluetooth** du buzzer (MAC de base + 1, constaté sur le Basic le 2026-12-20 et sur l'Advance le 2026-12-27 : le framework Arduino 2.0.17 est configuré à deux adresses universelles, où station Wi-Fi = base et Bluetooth = base + 1 ; la règle « + 2 » est celle de quatre adresses ; toujours lue par `esp_read_mac(…, ESP_MAC_BT)`, avant même d'initialiser la pile). L'annonce (31 octets au plus) porte les drapeaux et l'**UUID du service** (21 octets) ; le **nom** va dans la **réponse au scan** (16 octets), que Chrome lit pour sa liste.
- **Un service** à UUID propre au projet, annoncé pour que Chrome filtre la liste sur lui (`requestDevice({filters:[{services:[…]}]})`). **UUID définitifs** (choix d'Olivier du 2026-12-20, décision #243 : ceux de l'essai de la tranche 1 sont repris, `identity` est tiré à la tranche 3) ; à écrire tels quels dans l'US d'Angular :

  | Attribut | UUID |
  |---|---|
  | service | `17ace2bd-4c65-40e8-a56d-1dd6de2d238e` |
  | `identity` | `32978cd4-0cb9-4943-a2ae-befb29ef4546` |
  | `configuration` | `7417d50b-571b-4fe2-bf14-79ebb731c87c` |
  | `result` | `197ff8e6-fb4e-408b-b87c-1b15e1fa4266` |

- **Trois caractéristiques** :
  - `identity` (lecture) : JSON `{"account":"quiz_buzzer_03"}`, ou `{"account":null}` sans compte enregistré **valide** (nom et mot de passe dans les bornes de US-FW-022 CA-7 ; constat 8) ; **jamais** de mot de passe ni de Wi-Fi ; le nom est échappé en JSON ;
  - `configuration` (écriture avec réponse) : JSON d'au plus **512 octets** (taille maximale d'un attribut ; écriture longue « Prepare/Execute Write » acceptée, Chrome découpant selon le MTU), échappements JSON compris, un **objet** `{"wifiSsid":"…","wifiPassword":"…"}`, plus, facultatifs ensemble, `"accountName"` et `"accountPassword"` (un champ à `null` vaut absent, un champ d'un autre type qu'un texte est fautif ; constat 9), et `"hubFingerprint"`, l'empreinte du certificat du hub (US-FW-025 CA-4 à CA-6), obligatoire si le buzzer n'en a pas de valide ; et `"character"`, `"male"` ou `"female"` exactement, facultatif, le modèle de personnage des réactions (US-FW-014 CA-9, décision #294);
  - `result` (notification) : JSON `{"saved":true}` ou `{"invalid":["wifiPassword", …]}`, envoyé après chaque écriture reçue (une écriture de plus de 512 octets ne l'est jamais : CA-5, constat 15).

## Critères d'acceptance

| # | Étiquette | Critère | Résultat attendu |
|---|---|---|---|
| CA-1 | adaptateur | Le buzzer démarre | Dès l'écran d'init (US-FW-010 CA-1), avant le Wi-Fi, il **annonce** `BuzzOLive-XXXX` et le service du projet, que la configuration enregistrée soit valide ou non |
| CA-2 | logique | Le premier `auth_success` **depuis le démarrage** arrive (US-FW-005) | L'annonce **s'arrête** et la pile Bluetooth est **libérée** jusqu'au prochain démarrage : une coupure en partie (US-FW-015) ne la rallume pas. Un `401` ou un `400` au login (US-FW-005 CA-5, décision #210) laisse l'annonce : le buzzer arrêté reste appairable, le compte se corrige par le volet « Compte » (CA-6) |
| CA-3 | logique | Angular lit `identity` | Il reçoit `{"account":…}` : le nom du compte enregistré s'il est valide, sinon `null` (constat 8), rien d'autre |
| CA-4 | logique | Angular écrit `configuration` avec un Wi-Fi valide (bornes de US-FW-022 CA-7 : SSID de 1 à 32 octets, mot de passe de 8 à 63 octets), sans compte, et un compte **valide** (CA-7 de US-FW-022) est enregistré | Le Wi-Fi est **remplacé**, le compte **gardé** (et l'empreinte du hub et le personnage, s'ils ne sont pas écrits : US-FW-025 CA-6, US-FW-014 CA-9), la configuration enregistrée **en un bloc** (US-FW-022 CA-17) ; `result` notifie `{"saved":true}` ; le buzzer **redémarre 2 s après** (US-FW-022 CA-16, délai repris), le temps que la notification parte |
| CA-5 | logique | L'écriture porte un champ invalide (bornes de US-FW-022 CA-7), un JSON illisible, un seul des deux champs du compte, aucun compte (ou aucune empreinte du hub) alors que le buzzer n'en a pas de valide ; ou elle dépasse 512 octets | **Rien n'est enregistré**, aucun redémarrage. **Jusqu'à 512 octets**, `result` notifie `{"invalid":[…]}` avec les champs fautifs dans l'ordre `wifiSsid`, `wifiPassword`, `accountName`, `accountPassword`, puis `hubFingerprint` (US-FW-025 CA-6) et `character` (écrit, et ni `"male"` ni `"female"`) (un JSON illisible : les quatre premiers ; un seul des deux champs du compte : les deux ; aucun compte envoyé et aucun compte valide enregistré : `accountName` et `accountPassword` ; de même pour `hubFingerprint`). Les clés inconnues sont ignorées. **Au-delà**, l'écriture est refusée avant la lecture du JSON et `result` ne notifie **rien** (constat 15) |
| CA-6 | logique | L'écriture porte un Wi-Fi et un compte valides (`accountName` de 1 à 64 octets, `accountPassword` de 12 à 72 octets) | Le Wi-Fi et le compte sont enregistrés ensemble (avec l'empreinte du hub, US-FW-025 CA-5, et le personnage s'il est écrit), puis comme CA-4 |
| CA-7 | logique | Une écriture arrive pendant les 2 s qui précèdent le redémarrage | Elle est traitée comme une nouvelle écriture (CA-4 à CA-6) ; une écriture valide réenregistre et repousse le redémarrage de 2 s |
| CA-8 | rendu | Le buzzer n'a **aucune configuration valide** (US-FW-022 CA-9), ou le Wi-Fi enregistré **n'est pas rejoint 30 s** après `WiFi.begin` (le Wi-Fi reste réessayé derrière, US-FW-022 CA-11 réécrit) | L'**écran d'appairage** remplace l'écran d'init : titre « Appairage », le nom `BuzzOLive-XXXX`, et la consigne « Dans Buzz’O’Live sur le PC : Buzzers > Ajouter » (« › » n'est pas dans les 233 glyphes d'Oswald, `src/fonts/README.md`). Statique, sans QR, zones masquées, appui sans effet (comme D6, US-FW-022 CA-3, CA-4). Mise en page : tranche de code, avec les avances réelles d'Oswald |
| CA-9 | logique | L'écran d'appairage est affiché et le Wi-Fi est rejoint | L'écran d'init revient, la séquence continue (US-FW-023, puis login) |
| CA-10 | logique | La tranche 1 a montré que la pile Bluetooth tient | D6, le point d'accès, le portail captif, la page, le QR `WIFI:` et le bouton tenu à l'allumage (US-FW-022 CA-1 à CA-6, CA-10, CA-12 à CA-16) sont **retirés** du firmware, avec leurs tests et références ; `WebServer` et `DNSServer` ne sont plus liés |
| CA-11 | logique | Une écriture arrive, ou le délai de 2 s court, alors que `setup()` attend (Wi-Fi, recherche du hub, login) ou que `loop()` est arrêté (`401`, `400`) | Le rappel de la pile Bluetooth ne fait que **déposer** l'écriture reçue (une seule à la fois, la dernière gagne) ; la validation, l'enregistrement `nvs`, la notification et le redémarrage se font dans la **tâche principale**, par un `Poll` appelé à chaque tour des attentes de `setup()` (`StationConnection`, recherche du hub, réessais du login) et de la branche arrêtée de `loop()`. L'écran d'appairage à 30 s est affiché par l'attente du Wi-Fi. Aucun accès à `nvs` depuis la tâche Bluetooth |

**Preuves attendues** : la logique (fenêtre, identité, lecture et validation de l'écriture, enregistrement, délai) en `lib/`, testée en natif avec un port Bluetooth et une horloge simulés ; l'écran d'appairage par une référence `screen-render` ; l'adaptateur NimBLE compilé par la CI ; le contrôle à la main sur le Basic avec Chrome sous Windows (appairage de bout en bout avec l'écran Angular).

## Découpage proposé

1. **Firmware** `chore(build)` : essai de flash, la pile Bluetooth (NimBLE-Arduino **1.4.x**, compatible avec le framework Arduino 2.0.17 ; la pile Bluedroid du framework est trop lourde) liée et une annonce minimale, sur le Basic ; **mesure** de la flash avec et sans `WebServer` et `DNSServer` ; vérifier l'annonce et la réponse au scan (31 octets chacune), l'écriture longue de 512 octets depuis Chrome et la MAC Bluetooth. Résultat écrit dans cette US ; si la pile ne tient pas, la décision revient à Olivier.
2. **Hub** : la réponse UDP de US-FW-023.
3. **Firmware** `chore(config)` : la logique de CA-2 à CA-7 en `lib/`, dormante, testée en natif. **Faite** (décision #243), avec la logique de CA-11 (boîte aux lettres entre les deux tâches, choix d'Olivier).
4. **Angular** : l'écran « Buzzers › Ajouter » (Web Bluetooth), contre un faux buzzer en e2e si possible.
5. **Firmware** `feat(config)` (**faite**, décision #262) : le câblage (Bluetooth, écran d'appairage, US-FW-023), la configuration à quatre champs, la suppression de la page (CA-10) ; contrôle à la main de bout en bout.

## Tranche 1 : essai de flash (2026-12-20, décision #242)

Env `esp32-nimble-trial` (`platformio.ini`) : le firmware entier (`src/`, inchangé) plus NimBLE-Arduino **1.4.3** (rôles central et observateur retirés) et `tools/nimble-trial/NimbleTrial.cpp`, démarré par le crochet `initVariant()` du framework, avant `setup()`. Mesures de la CI de la PR #306 (job `esp32-build` 156229619006 ; application de 2 031 616 octets) :

| Build | Flash | RAM statique |
|---|---|---|
| `esp32` (inchangé, comme `main`) | 1 528 785 octets, 75,2 % | 50 944 octets |
| `esp32-nimble-trial` | 1 690 137 octets, 83,2 % | 57 164 octets |
| **Différence** (NimBLE, contrôleur Bluetooth et code d'essai) | **+161 352 octets, +7,9 points** | +6 220 octets |
| Symboles de `WebServer` et `DNSServer` dans l'ELF de `esp32` | 15 038 octets | |
| Symboles du code de la page (portail, requêtes, HTML, formulaire, point d'accès) | 5 389 octets | |
| **NimBLE sans la page** (estimation : essai − 20 427 octets) | **≈ 1 669 710 octets, 82,2 %**, marge ≈ 361 906 octets | |

**Conclusion : la pile tient.** Même avec la page, l'essai laisse 341 479 octets libres (16,8 %). L'estimation sans la page est **par défaut** : la somme des symboles ne compte ni les chaînes littérales (le HTML de la page), ni les tables anonymes, ni le code partagé avec le reste du firmware ; la vraie économie de CA-10 est un peu plus grande. La RAM statique ne dit pas le tas que le contrôleur et l'hôte NimBLE prennent à l'initialisation (non mesuré).

**Contrôle à la main** (Olivier, 2026-12-20, 15 h 17 à 15 h 31 ; CrowPanel Basic sur COM4, Chrome 158 sous Windows, branche à `765e465`, firmware normal de `main` `8bde0eb` remis ensuite ; script PowerShell 7 et page de test hors dépôt) : **11 PASS, 1 FAIL, 0 SKIP sur 12 assertions**, 2 observations.

| Assertion | Résultat |
|---|---|
| Build de `esp32-nimble-trial` | PASS |
| Flash de l'essai | PASS |
| Ligne série `NIMBLE-TRIAL BT-MAC 3C:DC:75:60:6A:C1` | PASS |
| Ligne série `NIMBLE-TRIAL ADVERTISING BuzzOLive-6AC1` | PASS |
| Nom = 4 derniers chiffres hexadécimaux de la MAC Bluetooth | PASS |
| MAC Bluetooth = MAC de base + 2 (base lue par esptool : `3C:DC:75:60:6A:C0`) | **FAIL** : base + 1 |
| Chrome filtre la liste sur l'UUID du service (annonce) | PASS |
| `device.name` lu par la page = `BuzzOLive-6AC1` | PASS |
| Écriture de 512 octets avec réponse, sans erreur | PASS |
| Notification `{"received":512}` | PASS |
| Ligne série `NIMBLE-TRIAL RECEIVED 512` | PASS |
| Firmware normal de `main` reflashé | PASS |

- **O2, nom dans la liste de Chrome** : oui (`BuzzOLive-6AC1`) : la réponse au scan est lue.
- **O1, écran au démarrage** : non, « il y a des artefacts avant l'affichage habituel » ; Olivier confirme qu'ils n'apparaissent pas avec le firmware normal. Cause non cherchée : dette « NimBLE : artefacts sur la dalle avant l'écran habituel au démarrage (essai seulement) ».
- **A06, classement : erreur de la spec, pas du code.** ESP-IDF v4.4.7, `components/esp_hw_support/port/esp32s3/Kconfig.mac` : avec deux adresses universelles (`ESP32S3_UNIVERSAL_MAC_ADDRESSES_TWO`), station Wi-Fi = base + 0 et Bluetooth = base + 1 ; « + 2 » est la règle à quatre adresses (défaut de l'ESP32 classique). Le constat montre que le framework du buzzer est à deux adresses ; le code lit `esp_read_mac(ESP_MAC_BT)` et il est juste. Le contrat Bluetooth est corrigé.
- **Écriture longue** : 512 octets passent avec les 12 blocs `msys_1` par défaut, MTU négocié par Chrome (la page ne voit pas comment Chrome découpe l'écriture).
- **Non vérifié par ce contrôle** : la taille de l'annonce et de la réponse au scan (31 octets chacune) n'est pas mesurée ; le firmware n'a pas joué de partie (ni hub, ni coexistence Wi-Fi et Bluetooth) ; écriture de plus de 512 octets et JSON réels (tranches 3 et 5) ; Edge et autres navigateurs. Aucun CA de US-FW-024 n'est tenu par cet essai.

**Contrat d'essai, provisoire** (`tools/nimble-trial/README.md`) : lignes série `NIMBLE-TRIAL BT-MAC …`, `NIMBLE-TRIAL ADVERTISING BuzzOLive-XXXX`, `NIMBLE-TRIAL RECEIVED N` ; service `17ace2bd-4c65-40e8-a56d-1dd6de2d238e`, `configuration` `7417d50b-571b-4fe2-bf14-79ebb731c87c` (écriture avec réponse, 512 octets), `result` `197ff8e6-fb4e-408b-b87c-1b15e1fa4266` (lecture, notification, `{"received":N}`). Pas de caractéristique `identity`, annonce permanente (relancée à chaque déconnexion) : CA-2 et CA-3 sont pour les tranches 3 et 5. Ces UUID peuvent être repris par la tranche 3 ; rien ne l'impose. **Repris** par la tranche 3 (choix d'Olivier, décision #243), devenus définitifs (section « Contrat Bluetooth »).

## Tranche 3 : logique dormante (2026-12-20, décision #243)

Code en `lib/config/`, **appelé par rien dans `src/`** : la tranche 5 crée l'adaptateur NimBLE (ports `BluetoothRadio`, `BluetoothResultNotifier`, `TaskLock`, valeur de `identity`) et appelle `BluetoothWindow::OnAuthSuccess` et `BluetoothConfiguration::Poll`. Tests natifs : suites `test_bluetooth_window`, `test_bluetooth_identity`, `test_bluetooth_configuration`, `test_configuration_mailbox` (les tests ne portent pas de numéro de CA : la correspondance se fait par leur nom).

| CA | Logique | Preuve |
|---|---|---|
| CA-2 | `BluetoothWindow` : le premier `OnAuthSuccess` appelle `BluetoothRadio::TurnOff` (annonce arrêtée, pile libérée), les suivants rien ; aucune autre entrée, donc un `401` ou un `400` la laisse ouverte | `BluetoothWindowTest.*` |
| CA-3 | `BluetoothIdentity(store.LoadAsSaved())` : `{"account":"<nom>"}` si le compte enregistré est valide (`HasValidAccount`), sinon `{"account":null}` | `BluetoothIdentityTest.*`, `AccountOutOfItsBoundsTest`, `AccountWithinItsBoundsTest` |
| CA-4 à CA-6 | `ConfigurationWrite::Read` lit l'écriture contre la configuration telle qu'enregistrée ; `BluetoothConfiguration` enregistre en un bloc (`ConfigurationStore::Save`), notifie `result`, programme le redémarrage | `BluetoothConfigurationTest.*`, `FieldOutOfItsBoundsTest`, `FieldWithinItsBoundsTest`, `HalfAccountTest`, `WithoutAValidSavedAccountTest`, `NotAnObjectTest` |
| CA-7 | `DelayedRestart` (2 s, partagé avec la page de US-FW-022) : une écriture valide repart de maintenant ; une invalide n'y touche pas (constat 10) | `AValidWriteDuringTheWaitPostponesTheRestart`, `AValidWriteDuringTheWaitIsSavedAgain`, `AnInvalidWriteDuringTheWaitKeepsTheRestartAlreadyPlanned` |
| CA-11 (logique) | `ConfigurationMailbox` : `Deposit` (tâche Bluetooth) et `Take` (tâche principale) sous un `TaskLock`, une écriture à la fois, la dernière gagne ; `BluetoothConfiguration::Poll` traite dans la tâche principale. Les appels de `Poll` dans `setup()` et `loop()` : tranche 5 | `ConfigurationMailboxTest.*` |

Le bloc `nvs` gardait alors ses six clés d'origine, hôte et port du hub compris (décision #239) : une écriture valide remplace le Wi-Fi, et le compte s'il est donné, et garde l'hôte et le port du hub tels qu'enregistrés (vides et `0` sans bloc) ; le firmware de `main` les lit encore pour le login jusqu'à US-FW-023 (constat 11).

## Tranche 5 : câblage (2026-12-26, décision #262)

| CA | Code | Preuve |
|---|---|---|
| CA-1 | `NimbleBluetooth::Start` (`src/`), appelé par `setup()` après `lcd.init()` et l'écran d'init, avant le Wi-Fi ; nom : `BuzzerName` (`lib/config/`) | `BuzzerNameTest.*` ; annonce constatée sur l'Advance (smoke test du 2026-12-27) |
| CA-2 | `ConnectionEventHandler` avertit `BluetoothWindow` (`AuthSuccessListener`) une fois l'`auth_success` dessiné ; `NimbleBluetooth::TurnOff` libère la pile | `TellsThePairingOfAnAuthSuccessOnceItIsRendered`, `TellsThePairingNothingForAnotherMessage` (`test_connection`), `BluetoothWindowTest.*` |
| CA-3 à CA-7 | inchangé (tranche 3) ; cinq champs : `hubFingerprint`, ignoré à cette tranche, est lu et enregistré depuis la décision #263 (US-FW-025) ; au-delà de 512 octets, refus de la pile sans `result` (CA-5, constat 15) | `test_bluetooth_configuration`, dont `SavesTheWrittenHubFingerprint`, `KeepsTheAccountOfAnOldSixKeyBlock` |
| CA-8, CA-9 | `PairingScreenDisplay`, `StationConnection`, `NetworkStartup`, `GfxScreen::ShowPairing` | `StationConnectionTest.*`, `NetworkStartupTest.*`, `PairingScreenDisplayTest.*`, référence `pairing` (`screen-render`) |
| CA-10 | tout est retiré ; `WebServer` et `DNSServer` ne sont plus inclus | étapes CI et suites supprimées |
| CA-11 | `PollingSleeper` coupe les attentes de `setup()` en tranches de 100 ms et appelle `Poll` après chacune ; `BuzzerLoop::Tick` l'appelle en premier, même arrêté ; mutex `FreeRtosTaskLock` | `PollingSleeperTest.*`, `TheLoopServesThePairingBeforeTheNetwork`, `TheLoopStillServesThePairingOnceTheNetworkIsHalted`, `TheLoopStillServesThePairingOnceTheStartupLoginIsRefused` (`test_startup`) |

**NimBLE-Arduino 2.6.1** sur les deux cartes, épinglée, rôles central et observateur retirés. Flash et RAM statique, avant (`main`, CI) et après (CI de la PR) :

| Build | Avant | Après | Différence |
|---|---|---|---|
| Basic `esp32` (2 031 616 octets) | 1 542 361 octets (75,9 %), RAM 50 932 | 1 673 645 octets (82,4 %), RAM 57 064 | +131 284 octets (+6,5 points), RAM +6 132 |
| Advance `esp32-advance` (4 194 304 octets) | 1 901 759 octets (45,3 %), RAM 61 452 | 2 066 863 octets (49,3 %), RAM 68 376 | +165 104 octets (+3,9 points), RAM +6 924 |

**Veille du Wi-Fi** : elle reste active (réglage par défaut des deux frameworks) tant que le Bluetooth est allumé, l'ESP-IDF l'exige ; l'Advance la coupe une fois la pile libérée. **Tas** : la mémoire du contrôleur est rendue au tas après l'arrêt (`esp_bt_controller_mem_release`).

**Lignes série** : `Bluetooth: advertising BuzzOLive-XXXX.` ou `Bluetooth: did not start.` ; `Free internal heap: before Bluetooth <n>, with Bluetooth <n>.` ; `No valid configuration: waiting for the pairing.` ; `Hub found at <adresse>:<port>.` ; `Bluetooth: off.` ou `Bluetooth: did not stop.` ; `Free internal heap: after Bluetooth <n>.`

## Constats reportés

1. **Choix de Claude** : nom annoncé, service unique, trois caractéristiques, JSON de 512 octets au plus, ordre des champs fautifs, délai de 2 s repris, écran d'appairage après 30 s sans Wi-Fi, textes de l'écran. Rien de cela n'est observable en partie.
2. **Web Bluetooth** : Chrome ou Edge seulement (ni Firefox, ni Safari, ni iPhone), et **contexte sécurisé** : Angular doit être ouvert en `http://localhost` sur le PC du hub (ou en HTTPS) ; ouvert depuis un autre appareil en `http://<adresse>`, le navigateur refuse le Bluetooth. Le PC doit avoir le Bluetooth. Un clic par buzzer dans la liste du navigateur (geste imposé par Chrome).
3. **Wi-Fi de la box en 5 GHz seul** : l'ESP32-S3 ne parle que le 2,4 GHz. Une box qui n'émet qu'en 5 GHz (rare) ne peut pas être rejointe : le buzzer reste sur l'écran d'appairage. *À rouvrir* si c'est constaté.
4. **Sans code, sans chiffrement** : tant qu'un buzzer n'a pas de hub, tout navigateur à portée peut lire son compte et écrire son Wi-Fi ; le mot de passe du Wi-Fi transite en clair sur la liaison Bluetooth (aucun appairage chiffré). Choix d'Olivier pour la cible « soirée entre proches » ; la fenêtre se ferme au premier `auth_success`.
5. **Coexistence Wi-Fi et Bluetooth** : avant `auth_success`, les deux partagent la radio (login et découverte plus lents) ; après, le Bluetooth est éteint. *À mesurer* à la tranche 5.
6. **Bouton tenu à l'allumage retiré** (CA-10) : il servait à rouvrir la page malgré une configuration valide ; le Bluetooth étant visible dès le démarrage tant qu'il n'y a pas de hub, il n'a plus d'usage.
7. **Partage entre buzzers (ESP-NOW)** : non retenu ; un clic par buzzer suffit. *À rouvrir* si dix clics lassent.
8. **`identity` sans compte valide** (choix de Claude, décision #243, démarrage) : un compte enregistré hors des bornes de US-FW-022 CA-7 (nom vide, mot de passe trop court…) est lu `null`, comme l'absence de compte : c'est la même règle que « aucun compte valide enregistré » de CA-5, et Angular sait qu'il doit ouvrir le volet « Compte ».
9. **Écriture qui n'est pas un objet, champ d'un autre type, champ à `null`** (choix de Claude, décision #243, démarrage) : un JSON lisible qui n'est pas un objet (tableau, texte, nombre, `null`) est traité comme illisible (les quatre champs) ; un champ d'un autre type qu'un texte est lu vide, donc fautif (comme le bloc enregistré, US-FW-022 CA-8) ; un champ du compte à `null` n'est pas écrit (deux à `null` gardent le compte enregistré, un seul compte comme « un seul des deux champs »).
10. **Écriture invalide pendant les 2 s** (choix de Claude **confirmé par Olivier le 2026-12-20**, décision #243 ; CA-7 ne le dit que pour l'écriture valide) : elle n'enregistre rien et ne touche pas au redémarrage déjà prévu, qui a lieu 2 s après la dernière écriture valide et applique celle-ci (« aucun redémarrage » de CA-5 lu comme « aucun de son fait »). Olivier a retenu ce comportement (carte du thread, 2026-12-20) : l'écriture valide étant déjà enregistrée, annuler le redémarrage laisserait le buzzer sur une configuration non appliquée.
11. **Hôte et port du hub gardés** (décision #239, tranche 3) : soldé par la tranche 5 (quatre champs, décision #262).
12. **JSON suivi de déchets accepté** (choix de Claude, décision #243, démarrage ; constat de la revue de la PR #307) : `deserializeJson` d'ArduinoJson s'arrête à la fin du premier objet et ne signale pas ce qui suit ; `{"wifiSsid":"…","wifiPassword":"…"}xyz` est donc lu comme l'objet seul et enregistré s'il est valide (vérifié avec ArduinoJson 7.4.3). Angular n'écrit que du JSON produit par `JSON.stringify` : comportement le plus simple gardé, sans test qui le fige (ce serait figer une tolérance de la bibliothèque, pas une règle voulue). *À rouvrir* si un client écrit autre chose qu'un objet JSON seul.
13. **`POST` du login pendant `setup()`** (tranche 5) : l'appel est bloquant ; une écriture reçue pendant lui n'est traitée qu'à sa fin (dette « `setup()` bloquant pendant l'init »). Il dure 5 s au plus, environ 10 s si la connexion TCP puis la poignée de main TLS traînent toutes deux (décision #282 ; **non mesuré**), sous les 15 s qu'Angular attend `result`.
14. **Choix de Claude de la tranche 5** (démarrage) : tranches de 100 ms ; écran d'appairage en trois lignes centrées, titre blanc, nom or, consigne lavande ; un arrêt manqué de la pile est écrit sur le port série et la veille du Wi-Fi reste alors active ; le Wi-Fi perdu pendant les réessais du login est attendu comme celui de la recherche du hub, l'écran d'appairage après 30 s (décision de l'ajout `fix(startup): keep the login going when the Wi-Fi drops`, qui révise le choix de la tranche 5 où seules l'attente du Wi-Fi et la recherche le faisaient).
15. **Écriture de plus de 512 octets** (CA-5, décision #284) : rien n'est enregistré et `result` ne notifie rien. Deux refus, lus et non constatés : le navigateur d'abord, `writeValueWithResponse` rejetant plus de 512 octets **sans rien envoyer** (`InvalidModificationError`, spécification Web Bluetooth) ; à défaut (autre client), NimBLE-Arduino 2.6.1, par une erreur ATT « Invalid Attribute Value Length » avant `onWrite` (`NimBLEServer.cpp`). Angular affiche alors « Échec : connexion perdue ou pas de réponse » (US-ANG-012 CA-15). Cas sans client connu : la configuration la plus longue d'Angular fait 386 octets, 407 avec `character` ; il y faudrait en plus une centaine de caractères échappés par JSON (US-FW-025 constat 7). La garde de `ConfigurationWrite` (les quatre premiers champs, `AWriteOf513BytesNotifiesTheFourFields`) reste testée en natif sans être atteinte par cet adaptateur ; les deux partagent `ConfigurationWrite::MaxBytes`.
16. **Champ `character`** (décisions #292 et #294) : lu, validé et gardé dans la `nvs` (`ConfigurationWrite`, `ConfigurationStore`). Un Angular qui ne l'envoie pas appaire le buzzer comme avant (`AWriteWithoutCharacterKeepsTheSavedOne`, `AWriteWithoutCharacterMakesANewBuzzerMale`) ; un firmware antérieur ignore la clé. Une écriture illisible rend toujours les quatre premiers champs, sans lui. `identity` ne le donne pas (CA-3). Le Basic l'enregistre sans l'utiliser (US-FW-014 CA-12).

## Sources

Essais et choix d'Olivier des 2026-12-18 au 2026-12-20 (thread du projet), décisions #231, #235, #239, #242, #243 ; US-FW-005 (CA-5), US-FW-010 (CA-1), US-FW-015, US-FW-022 (CA-3, CA-4, CA-7, CA-9 à CA-11, CA-16, CA-17), US-FW-023 ; `partitions-no-ota.csv` (application de 2 Mo), flash du Basic à 74,9 % (PR #297).
