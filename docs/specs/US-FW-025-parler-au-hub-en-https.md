# US-FW-025 — Parler au hub en HTTPS

- **Couche** : logique (`lib/startup/`, `lib/config/`) et adaptateur (`src/`, client TLS)
- **Statut** : **Implémentée (CA-1 à CA-9) le 2026-12-27** (tranche 4, `feat(startup): talk to the hub over HTTPS with a pinned certificate`, décision #263), **constatée sur l'Advance** le 2026-12-28 (`28b2732`) ; le Basic n'est que compilé. Rédigée le 2026-12-25 (décision #260).
- **Dépend du hub** : **oui**, il sert en TLS seul, génère son certificat et en publie l'empreinte (US-024 du hub, **codée**) : `GET /api/v1/certificate/fingerprint`, jeton `admin`, 64 chiffres hexadécimaux **en minuscules**. Et **dépend d'Angular** : il lit cette route et écrit `hubFingerprint` à l'appairage (US-ANG-013, **codée** ; US-FW-024).

## User story

> **En tant que** personne qui emprunte les buzzers,
> **quand** un buzzer se connecte à mon hub,
> **alors** son login, son WebSocket et ses téléchargements sont **chiffrés** et il ne parle **qu'à mon hub**, **sans rien saisir de plus** qu'aujourd'hui.

## Contexte

- SonarQube Cloud signale `cpp:S5332` (« Using HTTP is insecure ») sur l'URL du login (`lib/startup/HttpTokenFetcher.h`) : la porte de `main` est rouge depuis le 2026-12-18 (Security Rating B). `NOSONAR` est interdit (décision #175) ; **choix d'Olivier du 2026-12-25 : passer en HTTPS** plutôt que d'accepter l'alerte.
- Avant cette US, tout le trafic buzzer ↔ hub était en clair : `POST /api/v1/token` (identifiants), `ws://` (jeton), `GET` des jingles et des photos (jeton `Bearer`). La dette « Login et WebSocket en HTTP clair » est soldée par la tranche 4.
- Le hub est **trouvé par UDP à une adresse IP qui change** selon le PC (US-FW-023) : **aucune autorité publique ne peut signer** son certificat, et un certificat lié à une IP n'a pas de sens.

## Choix d'Olivier (2026-12-25, décision #260)

- **Certificat auto-signé du hub, épinglé par le buzzer** : le hub génère son certificat à son premier démarrage et le garde ; Angular lit son **empreinte SHA-256** auprès du hub et la **transmet au buzzer pendant l'appairage Bluetooth** (US-FW-024) ; le buzzer n'accepte que le certificat qui porte cette empreinte, quelle que soit l'IP.
- Écartés : une autorité locale flashée dans chaque buzzer (plus lourd, renouvellement sans intérêt ici) ; TLS **sans** vérification (chiffre sans authentifier : un faux hub passe, Sonar se tait pour de mauvaises raisons).

## Périmètre

1. le **client TLS** du buzzer pour le login, le WebSocket et les GET de jingle et de photo (CA-1 à CA-3) ;
2. l'**empreinte** : sa place dans la configuration enregistrée et dans l'écriture Bluetooth (CA-4 à CA-6) ;
3. le **refus** sans empreinte ou sur empreinte différente (CA-7 à CA-9) ;
4. le **hub** : TLS, certificat, publication de l'empreinte (section dédiée) ; **Angular** : lecture de l'empreinte et écriture au buzzer.

**Hors périmètre** : un certificat renouvelé (voir constat 2) ; la page de configuration par point d'accès (retirée par US-FW-024 CA-10) ; le chiffrement des secrets dans la partition `nvs` (US-FW-022 constat 2).

## Critères d'acceptance

| # | Étiquette | Critère | Résultat attendu |
|---|---|---|---|
| CA-1 | logique | Le buzzer demande un token (US-FW-005 CA-3) | `POST https://<hôte>:<port>/api/v1/token` : le schéma est `https`, l'hôte et le port viennent de la découverte (US-FW-023), le corps est inchangé |
| CA-2 | logique | Le buzzer ouvre le WebSocket (US-FW-004) | `wss://` à la même adresse, mêmes messages ; la vérification de l'empreinte (CA-7) précède l'envoi du jeton |
| CA-3 | logique | Le buzzer télécharge un jingle ou une photo (US-FW-021 CA-12, US-FW-020) | `GET https://…` avec `Authorization: Bearer`, vérification de l'empreinte avant l'envoi de l'en-tête ; `HttpGetRequest` n'émet **plus** de requête en `http` (le schéma `https` est le seul accepté) |
| CA-4 | logique | La configuration est lue ou enregistrée | Elle porte une empreinte `hubFingerprint` de **64 chiffres hexadécimaux** (SHA-256), enregistrée avec le Wi-Fi et le compte, en un bloc (US-FW-022 CA-8) |
| CA-5 | logique | Angular écrit `configuration` (US-FW-024 CA-4 à CA-6) avec `hubFingerprint` valide | Elle est enregistrée ; la limite de 512 octets de l'écriture tient (64 caractères de plus) ; `identity` ne l'expose pas |
| CA-6 | logique | L'écriture porte un `hubFingerprint` mal formé (longueur, caractère) | **Rien n'est enregistré** ; `result` notifie `{"invalid":["hubFingerprint"]}` (US-FW-024 CA-5) ; sans le champ, l'empreinte déjà enregistrée est **gardée** |
| CA-7 | logique | La poignée de main TLS aboutit | Le buzzer compare le SHA-256 du certificat présenté à `hubFingerprint` **avant** d'envoyer identifiants ou jeton ; égal : la connexion continue |
| CA-8 | logique | L'empreinte diffère (autre hub, hub dont le certificat a changé) | **Aucun octet** applicatif n'est envoyé, la connexion est fermée, le résultat est celui d'un hub injoignable (`LoginStatus::Failed`, nouvelle tentative, US-FW-005) ; **jamais** de repli sur HTTP |
| CA-9 | logique | Le buzzer n'a **pas d'empreinte** enregistrée (buzzer d'avant cette US, ou jamais réappairé) | Il ne se connecte **pas** au hub et ne tombe pas en HTTP : l'**écran d'appairage** (US-FW-024 CA-8) reste affiché, avec une ligne qui demande de le réappairer depuis Angular |

**Preuves attendues** : l'URL, le refus de `http`, la validation et l'enregistrement de l'empreinte par des tests natifs en `lib/` (client TLS simulé) ; la comparaison d'empreinte par un test natif sur des certificats fixes ; l'adaptateur TLS compilé par la CI ; le contrôle contre le vrai hub, puis contre un hub au certificat différent, par un smoke test.

## Tranche 4 : câblage (2026-12-27, décision #263)

| CA | Code | Preuve |
|---|---|---|
| CA-1 | `HttpTokenFetcher` ; `ArduinoHttpPoster` (`src/`) sur `PinnedTlsClient` | `HttpTokenFetcherTest.PostsTheSavedAccountToTheLoginRouteOfTheFoundHubReadAtTheLogin` |
| CA-2 | `WebSocketConnectionOpener` (`beginSSL`) et `PinnedWebSocketsNetwork` (`src/`) | compilé par la CI ; smoke test |
| CA-3 | `HttpGetRequest` (`https` seul, port 443 par défaut) ; `WiFiHttpStream` (`src/`) sur `PinnedTlsClient` | `HttpGetRequestTest.*`, `RefusedUrlTest.HasNoRequest` (dont `http://`), `PortBoundTest` (`test_http_stream`) |
| CA-4 | `BuzzerConfiguration::hubFingerprint`, `IsSha256Fingerprint`, `ConfigurationStore` | `HubFingerprint/ConfigurationFieldBoundTest` (0, 63, 64, 65 chiffres, minuscules, majuscules, caractère non hexadécimal, octet nul), `SavesTheFiveFieldsInOneBlock`, `LoadsTheSavedConfigurationUnchanged` |
| CA-5 | `ConfigurationWrite`, `BluetoothIdentity` | `SavesTheWrittenHubFingerprint`, `TheLongestConfigurationFitsInAWrite`, `WithoutAHubFingerprintGivesTheSavedAccountAlone` |
| CA-6 | `ConfigurationWrite` | `FieldOutOfItsBoundsTest` (quatre cas `hubFingerprint` : rien d'enregistré, champ notifié, pas de redémarrage), `KeepsTheSavedAccountWhenOnlyTheWifiIsWritten` et `AHubFingerprintWrittenAsNullKeepsTheSavedOne` (gardée), `WithoutAValidHubFingerprintTest` |
| CA-7, CA-8 | `PinnedHandshake` (`lib/connection/`) : ouvrir, contrôler l'empreinte, fermer si elle diffère ; `PinnedTlsClient` (`src/`) appelle `setInsecure()` à sa construction, lui prête `connect`, `verify(empreinte, nullptr)` et `stop()` du framework, et ne rend un succès que sur `Accepted` | `PinnedHandshakeTest.*` (`test_pinned_handshake`) ; `verify` constaté sur les deux cartes par l'essai de la tranche 1 (2026-12-25 et 26 : bonne empreinte acceptée, mauvaise refusée sans octet applicatif, dates ignorées) ; statut négatif rendu `Failed` : `FailsEvenWhenTheBodyCarriesAToken` ; `PinnedTlsClient` : compilé, smoke test |
| CA-9 | `ConfigurationStore::Load` sans valeur, donc `NetworkStartup` affiche l'écran d'appairage existant | `ShowsThePairingScreenAloneWithoutAHubFingerprint`, `SixKeyBlockTest.IsNotAValidConfiguration` |

**Écart avec les « Preuves attendues »** : pas de test natif de la comparaison d'empreinte sur des certificats fixes. Elle est faite par `verify` du framework, que les tests natifs ne lient pas. L'ordre du contrôle autour d'elle est prouvé en natif depuis la décision #279.

**Flash et RAM statique** (CI) :

| Build | `main` (`2f8b89a`) | Tranche 4 | Différence |
|---|---|---|---|
| Basic `esp32` (2 031 616 octets) | 1 673 645 octets (82,4 %), RAM 57 064 | 1 676 985 octets (82,5 %), RAM 57 116 | +3 340 octets, RAM +52 |
| Advance `esp32-advance` (4 194 304 octets) | 2 066 863 octets (49,3 %), RAM 68 376 | 1 999 615 octets (47,7 %), RAM 68 440 | −67 248 octets, RAM +64 |

`HTTPClient` et la bibliothèque WebSockets liaient déjà mbedTLS dans `main`, d'où le faible écart du Basic. La baisse de l'Advance vient probablement du paquet de certificats racine, que la bibliothèque WebSockets n'appelle plus (**déduit**, non vérifié).

**Lignes série**, une par connexion TLS (login, WebSocket, son, photo), jamais de secret :
- `TLS: connected to <hôte>:<port> in <n> ms, certificate accepted. Free internal heap: <n>, lowest <n>. Stack left: <n>.` (octets ; `lowest` depuis le démarrage)
- `TLS: certificate refused from <hôte>:<port>, nothing sent.`
- `TLS: could not connect to <hôte>:<port>.`

## À reporter dans quiz-live-server

Fait par US-024 du hub (décision #289 du hub), qui fait foi ; la demande d'origine :


- Servir **HTTP et WebSocket en TLS** sur le **même port** que maintenant (le port de la découverte UDP, US-FW-023, ne change pas) ; TLS 1.2 au moins.
- Générer au premier démarrage une paire clé / certificat auto-signé (durée de vie longue, plusieurs années), la garder dans un dossier de données du hub, la **réutiliser** ensuite : une empreinte qui change à chaque lancement obligerait à réappairer tous les buzzers.
- Publier l'**empreinte SHA-256** du certificat à Angular par un point d'accès authentifié par le jeton d'Angular (nom à fixer par le hub).
- Docs du hub : Angular et le navigateur doivent **faire confiance au certificat** (exception une fois, ou page d'aide) ; notice pour l'emprunteur.

## Constats reportés d'office

1. **Place sur le Basic** : la partition d'application du Basic fait 1 310 720 octets et le build `esp32` y occupait 82,8 % à `cd23b5f` (`JALON-ecrans-des-maquettes.md`, constat flash, à relire sur la CI). **Levé** : le client TLS tient (tableau de la tranche 4) ; environ 40 Ko de tas interne par connexion (essai de la tranche 1).
2. **Certificat renouvelé** : si le hub perd son certificat (dossier supprimé, nouveau PC), toutes les empreintes sont fausses : il faut réappairer chaque buzzer (CA-9). Pas de renouvellement prévu.
3. **Validité et date** : l'ESP32 n'a pas d'horloge fiable ; la comparaison d'empreinte **ignore les dates** du certificat, **constaté** sur les deux cartes à la tranche 1.
4. **Hôte et empreinte** : le certificat n'est pas lié à une IP ; seul le SHA-256 compte.
5. **Découverte UDP en clair** : l'annonce `BUZZOLIVE?HUB` reste en clair ; elle n'authentifie rien et n'en a plus besoin, l'empreinte le fait.

6. **Choix de Claude de la tranche 4** (démarrage, hors partie jouée) : un bloc enregistré sans empreinte valide est une configuration invalide, l'écran d'appairage existant s'affiche et sa consigne (« Dans Buzz’O’Live sur le PC : Buzzers > Ajouter ») est la ligne de CA-9 ; une écriture sans `hubFingerprint` alors qu'aucune empreinte valide n'est enregistrée est refusée (`{"invalid":["hubFingerprint"]}`) ; ce champ vient après `accountPassword` dans `invalid` ; `null` vaut absent ; un JSON illisible ou trop long rend toujours les quatre champs d'origine ; minuscules et majuscules acceptées.
7. **512 octets** : les cinq champs à leur longueur maximale y tiennent (`TheLongestConfigurationFitsInAWrite`), sauf si plus d'une centaine de leurs caractères sont échappés par JSON (`"`, `\`) : écriture alors refusée (US-FW-024 constat 15).
8. **Bibliothèque WebSockets** : sa couche ESP32 n'appelle pas `setInsecure()` quand on lui donne une empreinte (la connexion échoue) et cherche l'hôte dans le certificat. Le firmware fournit donc la couche réseau (`WEBSOCKETS_NETWORK_TYPE=10`), pour `ws://` comme pour `wss://` : aucune connexion en clair n'est possible. La version publiée 2.7.3 ne compile pas ainsi (issue #975) : le commit qui la corrige est épinglé (dette).
9. **Délais** : 5 s pour la connexion TCP, puis 5 s pour la poignée de main (120 s par défaut dans le framework). `loop()` peut donc attendre environ 10 s à chaque tentative de reconnexion du WebSocket contre un hub qui accepte la connexion sans répondre, 5 s auparavant.
10. **Mémoire de l'Advance** : jusqu'à quatre connexions TLS à la fois (WebSocket, login de renouvellement, son, photo) pour 101 Ko de tas interne libre : les allocations de mbedTLS vont en PSRAM (`mbedtls_platform_set_calloc_free`, au démarrage). **Constaté** au premier smoke test (2026-12-27, `011c2c2`) : restées en RAM interne, elles échouaient dès le login (`-32512`, « Memory allocation failed »), le Bluetooth encore allumé ; le réglage `CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC` était sans effet, pioarduino ne remplaçant pas `libmbedcrypto.a`. Les piles qui font du TLS passent à 12 288 octets. **Constaté** au deuxième (2026-12-28, `42be063`) : tout passe, mais le tas interne est tombé à **188 octets** pendant les téléchargements (Bluetooth éteint) et à environ 2 000 octets quand Bluetooth, Wi-Fi et login se croisent ; pile restante la plus petite : 7 852 octets ; poignée de main de 355 à 678 ms. Cause **déduite du code** d'Arduino et de l'ESP-IDF, non mesurée : les tampons dynamiques du Wi-Fi et de lwIP, en RAM interne. Ils vont désormais en PSRAM (`CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP`), avec des tampons d'émission fixes (`WiFi.useStaticBuffers(true)`), les seuls permis alors. **Constaté** au troisième (2026-12-28, `28b2732`) : creux de **6 380 octets**, presque atteint (6 900) dès le démarrage, quand la tâche du login d'ouverture (pile de 12 288 octets) tourne avec le Bluetooth encore allumé ; environ 70 Ko libres ensuite, à l'ouverture de chaque connexion. `lowest` additionne le minimum de chaque région depuis le démarrage : il borne le creux par le bas, sans dire celui des téléchargements seuls (dette). Image stable et son entendu ; débit d'un son stéréo **non mesuré**.
11. **Hub tué** : il ferme la connexion TCP sans l'annoncer en TLS ; le buzzer doit y voir une coupure (US-FW-006), comme sans TLS. **Constaté** sur l'Advance le 2026-12-28 (hub arrêté de force, remplacé : le buzzer retente et refuse le mauvais certificat).

## Découpage proposé (une PR par session)

| Tranche | Dépôt | Contenu |
|---|---|---|
| 1 | firmware | **Faite** : `chore(build)` essai, client TLS à empreinte sur le Basic puis l'Advance, flash et tas mesurés (constats 1 et 3) ; retiré à la tranche 4 |
| 2 | hub | **Faite** (US-024 du hub) : `feat` : TLS, certificat persistant, empreinte publiée |
| 3 | Angular | **Faite** (US-ANG-013) : `feat` : confiance au certificat, lecture de l'empreinte, écriture au buzzer à l'appairage |
| 4 | firmware | **Faite** : `feat(startup)`, CA-1 à CA-9 câblés (login, WSS, GET) ; **la dette Sonar est soldée ici** |

La porte Sonar de `main` est restée rouge jusqu'à la tranche 4 (choix d'Olivier).

## Sources

`lib/startup/HttpTokenFetcher.h`, `lib/sound/HttpGetRequest.h`, US-FW-004, US-FW-005, US-FW-020, US-FW-021, US-FW-022, US-FW-023, US-FW-024, US-024 du hub, US-ANG-013, décisions #175 (garde Sonar), #260 et #263.
