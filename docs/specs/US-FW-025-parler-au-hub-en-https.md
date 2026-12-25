# US-FW-025 — Parler au hub en HTTPS

- **Couche** : logique (`lib/startup/`, `lib/config/`) et adaptateur (`src/`, client TLS)
- **Statut** : À implémenter. Rédigée le 2026-12-25 (`docs(specs): log in the buzzer over HTTPS`, décision #260). Aucun code.
- **Dépend du hub** : **oui**, trois choses nouvelles, à spécifier et coder dans `quiz-live-server` (section « À reporter dans quiz-live-server ») : le hub sert en TLS, il génère son certificat, il en publie l'empreinte. Et **dépend d'Angular** : l'empreinte passe par l'écran d'appairage (US-FW-024).

## User story

> **En tant que** personne qui emprunte les buzzers,
> **quand** un buzzer se connecte à mon hub,
> **alors** son login, son WebSocket et ses téléchargements sont **chiffrés** et il ne parle **qu'à mon hub**, **sans rien saisir de plus** qu'aujourd'hui.

## Contexte

- SonarQube Cloud signale `cpp:S5332` (« Using HTTP is insecure ») sur l'URL du login (`lib/startup/HttpTokenFetcher.h`) : la porte de `main` est rouge depuis le 2026-12-18 (Security Rating B). `NOSONAR` est interdit (décision #175) ; **choix d'Olivier du 2026-12-25 : passer en HTTPS** plutôt que d'accepter l'alerte.
- Tout le trafic buzzer ↔ hub est aujourd'hui en clair : `POST /api/v1/token` (identifiants), `ws://` (jeton), `GET` des jingles et des photos (jeton `Bearer`). La dette « Login et page de configuration en HTTP clair » (`DEBTS.md`) le constate.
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

## À reporter dans quiz-live-server

- Servir **HTTP et WebSocket en TLS** sur le **même port** que maintenant (le port de la découverte UDP, US-FW-023, ne change pas) ; TLS 1.2 au moins.
- Générer au premier démarrage une paire clé / certificat auto-signé (durée de vie longue, plusieurs années), la garder dans un dossier de données du hub, la **réutiliser** ensuite : une empreinte qui change à chaque lancement obligerait à réappairer tous les buzzers.
- Publier l'**empreinte SHA-256** du certificat à Angular par un point d'accès authentifié par le jeton d'Angular (nom à fixer par le hub).
- Docs du hub : Angular et le navigateur doivent **faire confiance au certificat** (exception une fois, ou page d'aide) ; notice pour l'emprunteur.

## Constats reportés d'office

1. **Place sur le Basic** : la partition d'application du Basic fait 1 310 720 octets et le build `esp32` y occupait 82,8 % à `cd23b5f` (`JALON-ecrans-des-maquettes.md`, constat flash, à relire sur la CI) ; un client TLS (mbedTLS) et sa mémoire vive ne sont **pas mesurés**. La tranche 1 le mesure avant tout le reste ; si le Basic ne tient pas, la décision revient à Olivier (l'Advance a 16 Mo de flash).
2. **Certificat renouvelé** : si le hub perd son certificat (dossier supprimé, nouveau PC), toutes les empreintes sont fausses : il faut réappairer chaque buzzer (CA-9). Pas de renouvellement prévu.
3. **Validité et date** : l'ESP32 n'a pas d'horloge fiable ; la comparaison d'empreinte **ignore les dates** du certificat (à vérifier à la tranche 1 : l'API du framework Arduino 2.0.17 peut vérifier les dates avant l'empreinte).
4. **Hôte et empreinte** : le certificat n'est pas lié à une IP ; seul le SHA-256 compte.
5. **Découverte UDP en clair** : l'annonce `BUZZOLIVE?HUB` reste en clair ; elle n'authentifie rien et n'en a plus besoin, l'empreinte le fait.

## Découpage proposé (une PR par session)

| Tranche | Dépôt | Contenu |
|---|---|---|
| 1 | firmware | `chore(build)` essai : client TLS à empreinte sur le Basic, flash et tas mesurés (constats 1 et 3) |
| 2 | hub | `feat` : TLS, certificat persistant, empreinte publiée |
| 3 | Angular | `feat` : confiance au certificat, lecture de l'empreinte, écriture au buzzer à l'appairage |
| 4 | firmware | `feat(startup)` : CA-1 à CA-9 câblés (login, WSS, GET) ; **la dette Sonar est soldée ici** |

La porte Sonar de `main` reste rouge jusqu'à la tranche 4 (choix d'Olivier).

## Sources

`lib/startup/HttpTokenFetcher.h`, `lib/sound/HttpGetRequest.h`, US-FW-004, US-FW-005, US-FW-020, US-FW-021, US-FW-022, US-FW-023, US-FW-024, `DEBTS.md` (« Login et page de configuration en HTTP clair »), décisions #175 (garde Sonar) et #260.
