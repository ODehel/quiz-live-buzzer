# US-FW-023 — Trouver le hub sur le réseau

- **Couche** : logique (`lib/startup/`) et adaptateur (`src/`, `WiFiUDP`)
- **Statut** : **CA-1 à CA-7 tenus en logique depuis le 2026-12-26** (tranches 2 et 3 en une PR, choix d'Olivier : `feat(config): pair the buzzer over Bluetooth from Angular`, décision #262) ; adaptateur `WiFiUdpDiscoverySocket` **constaté sur l'Advance** contre un vrai hub (smoke test du 2026-12-27 : CA-1 à CA-6, et la recherche sans fin de CA-7 ; le Wi-Fi perdu pendant la recherche ne l'est pas). Rédigée le 2026-12-19 (décision #239).
- **CA-8 ajouté le 2027-01-01** (décision #274) : le hub est cherché de nouveau pendant une coupure. Tenu en logique ; à constater sur l'Advance
- **CA-9 ajouté le 2027-01-01** (décision #275) : le hub est cherché aussi entre deux essais du login de `setup()`. Tenu en logique ; à constater sur l'Advance
- **Dépend du hub** : **oui**, sa réponse UDP (US-023 du hub, codée : `{"service":"buzzolive-hub","port":<port>}`). Ce port est celui du TLS, le seul du hub (US-FW-025).

## User story

> **En tant que** personne qui emprunte les buzzers Buzz'O'Live,
> **quand** je lance le hub sur **mon** PC, branché à **ma** box, et que les buzzers ont rejoint le Wi-Fi de cette box (US-FW-024),
> **alors** chaque buzzer trouve seul l'adresse et le port du hub, **sans rien saisir**, quel que soit le PC.

## Contexte

Le 2026-12-18, Olivier a essayé la configuration par point d'accès (US-FW-022, décision #235) sur Android : le portail captif ne s'ouvre pas toujours, et la saisie de six champs, à refaire pour chacun des dix buzzers, est trop fastidieuse. Décision #239 (2026-12-18 et 2026-12-19) : le PC du hub et de l'application Angular **reste sur le Wi-Fi de la maison** ; les buzzers apprennent ce Wi-Fi par **Bluetooth depuis Angular** (US-FW-024) ; le hub tourne sur le **PC de l'emprunteur**, dont l'adresse n'est connue de personne ; le buzzer la trouve par une **annonce UDP** (mDNS écarté : bibliothèque et flash, le Basic est à 75 % ; adresse saisie écartée : personne ne la connaît). Un routeur de voyage apporté avec les buzzers a été envisagé puis écarté par Olivier : le PC doit garder son Wi-Fi.

## Périmètre

1. la **demande** du buzzer, diffusée sur le réseau après la connexion au Wi-Fi (CA-1, CA-2) ;
2. la **lecture de la réponse** du hub et l'adresse retenue (CA-3 à CA-5) ;
3. l'**usage** de cette adresse par le login et le WebSocket (CA-6) ;
4. l'**attente** sans fin tant qu'aucun hub ne répond (CA-7) ;
5. la **recherche pendant une coupure**, pour un hub revenu à une autre adresse (CA-8) ;
6. la **recherche pendant les réessais du login du démarrage**, pour un hub qui a bougé depuis sa première découverte (CA-9).

**Hors périmètre** : la réponse du hub (dépôt `quiz-live-server`) ; le pare-feu de Windows sur le PC de l'emprunteur (constat 5) ; l'écran pendant la recherche (constat 4).

## Contrat attendu du hub

Choix de Claude (constats reportés d'office : démarrage, hors partie jouée), à confirmer par la session `docs(specs)` du hub, qui fait foi une fois écrite :

- **Port UDP de découverte** : **47 000**, fixe et identique pour tous (le port HTTPS du hub, lui, est réglable et c'est justement ce que la réponse apprend au buzzer).
- **Demande** (buzzer → diffusion `255.255.255.255:47000`) : les 13 octets ASCII `BUZZOLIVE?HUB`, rien d'autre.
- **Réponse** (hub → adresse et port **source** de la demande, en unicast) : un objet JSON d'une ligne, `{"service":"buzzolive-hub","port":<port HTTPS du hub>}`, 128 octets au plus. L'**adresse du hub** est l'adresse **source** du paquet de réponse : le hub n'écrit pas son adresse (il peut en avoir plusieurs).
- Le hub ne répond à rien d'autre sur ce port.

## Critères d'acceptance

| # | Étiquette | Critère | Résultat attendu |
|---|---|---|---|
| CA-1 | logique (décision) et adaptateur (`WiFiUDP`) | Le Wi-Fi est connecté (US-FW-022 CA-11) et le buzzer n'a pas encore d'adresse de hub | Il ouvre d'abord **une** socket UDP sur un port local (`WiFiUDP::begin`), pour recevoir la réponse en unicast, puis diffuse la demande (13 octets `BUZZOLIVE?HUB`) vers `255.255.255.255:47000`, depuis un port local quelconque, **avant** tout login (US-FW-005 CA-3) |
| CA-2 | logique | Aucune réponse valide n'est arrivée **1 s** après la dernière demande | Il diffuse à nouveau la demande ; une demande par seconde au plus |
| CA-3 | logique | Un paquet arrive en réponse | Il est **valide** si c'est, en 128 octets au plus, **un seul** objet JSON (blancs JSON permis autour, dont un `\n` final ; tout autre octet après l'objet : invalide) dont `service` vaut exactement la chaîne `buzzolive-hub` et dont `port` est un **nombre entier JSON** de **1 à 65535** (`3000.0`, `"3000"` : invalides) ; les autres clés sont **ignorées**. Le buzzer retient alors l'**adresse source** du paquet et ce port, et cesse de diffuser |
| CA-4 | logique | Un paquet invalide arrive (autre texte, JSON illisible, `service` différent, `port` absent, non entier ou hors bornes, plus de 128 octets) | Il est **ignoré** : ni adresse retenue, ni message, ni arrêt des demandes |
| CA-5 | logique | Plusieurs réponses valides arrivent | La **première** lue est retenue, les autres sont ignorées (un seul hub par réseau, constat 2) |
| CA-6 | logique | Une adresse est retenue | Le login (`POST https://<adresse>:<port>/api/v1/token`, US-FW-005 CA-3) et le WebSocket (`wss://<adresse>:<port>/ws`) utilisent **cette** adresse et ce port, jusqu'à ce que CA-8 en adopte une autre ; aucun hôte ni port n'est lu dans la configuration enregistrée (US-FW-022 CA-7) ni compilé (US-FW-022 CA-18) |
| CA-7 | logique | Aucun hub ne répond | Le buzzer **réessaie sans fin** (CA-2), `setup()` restant bloquant (dette « `setup()` bloquant pendant l'init »). Si le **Wi-Fi tombe** pendant la recherche, il revient à l'attente du Wi-Fi (US-FW-022 CA-11), puis reprend la recherche, comme le login (CDC §9 : il tente indéfiniment, sans jamais s'éliminer) ; l'écran d'init reste ; seul un Wi-Fi perdu plus de 30 s ramène l'écran d'appairage (US-FW-024 CA-8) |
| CA-8 | logique | Une connexion au hub est **perdue**, ou un essai de connexion échoue, après le démarrage | À chaque tour de `loop()`, **sans le bloquer**, le buzzer cherche le hub comme au démarrage (mêmes demande, port, période d'**une seconde au moins** et règles de réponse : CA-1 à CA-4), la première demande partant aussitôt. Une réponse venue de **l'adresse et du port connus** ne change rien : les essais continuent (US-FW-006 CA-8). Une réponse venue d'une **autre adresse ou d'un autre port** est **adoptée** : le WebSocket est rouvert vers elle aussitôt, le login suivant y va aussi ; aucune autre adresse n'est adoptée pendant les **15 s** qui suivent. La recherche **cesse** dès qu'un WebSocket est ouvert, et reprend à la perte suivante. Un `connect()` vers un hôte muet bloque `loop()` (US-FW-006 CA-8) : aucune demande ne part pendant ce temps |
| CA-9 | logique | Le login de `setup()` a échoué (ni `401` ni `400`) et le buzzer attend l'essai suivant (US-FW-005, 5 s) | Pendant cette attente, le buzzer cherche le hub comme au démarrage (mêmes demande, port, période d'**une seconde au moins** et règles de réponse : CA-1 à CA-4), la première demande partant après 100 ms ; la socket est fermée à la fin de l'attente. Une réponse de **l'adresse et du port connus** ne change rien. Une réponse venue d'une **autre adresse ou d'un autre port** est **adoptée** et l'attente s'**arrête** : l'essai suivant y va aussitôt (CA-6). Aucun délai de 15 s ici : un essai de login bloque `setup()` au moins le temps de son échec, et la recherche ne reprend qu'après lui |

**Preuves** (décision #262), suites `test_hub_discovery` (sauf mention), port UDP et horloge simulés :

| CA | Code | Preuve |
|---|---|---|
| CA-1, CA-2 | `HubDiscovery::Find`, `HubSearch::Poll` | `AsksTheWholeNetworkForTheHubAtOnce`, `AsksAgainEverySecondUntilTheHubAnswers` (une socket, demandes à 0, 1, 2 et 3 s), `NetworkStartupTest.SearchesTheHubOnlyOnceTheWifiIsThere` (`test_network_startup`) |
| CA-3, CA-4 | `HubAddressIn` (`HubAnswer.h`) | les tests de lecture de la réponse (127, 128 et 129 octets, port 0, 1, 65535 et 65536, décimale, texte, octet après l'objet, `service` autre), `IgnoresAnInvalidAnswer`, `ReadsTheAnswerBehindAnInvalidPacketInTheSameTurn` |
| CA-5 | `HubDiscovery`, `HubSearch` | `KeepsTheFirstOfTwoValidAnswers`, `ClosesTheSocketOnceTheHubIsFound` |
| CA-6 | `HttpTokenFetcher`, `WebSocketConnectionOpener` (`src/`, sans test natif) | `HttpTokenFetcherTest.PostsTheSavedAccountToTheLoginRouteOfTheFoundHubReadAtTheLogin` |
| CA-7 | `StationConnection::WaitUntilConnected`, appelé à chaque tour de la recherche | `WaitsForALostWifiThenAsksAgain`, `ShowsThePairingScreenWhenTheWifiIsLostForThirtySeconds` |
| CA-8 | `HubRelocation` (`lib/connection/`), `HubSearch`, `HubLocation` ; `WebSocketConnectionOpener::Open` (`src/`, sans test natif) | `test_hub_relocation` : `ReconnectsAtOnceToTheHubThatAnswersFromAnotherAddress`, `FollowsTheHubToAnotherPort`, `LeavesTheConnectionAloneWhenTheHubAnswersFromTheSameAddress`, `AsksNothingBeforeALoss`, `StopsAskingOnceAConnectionIsEstablished`, `FollowsTheHubAgainAtTheNextLoss`, `LeavesFifteenSecondsToAnAdoptedAddressBeforeMovingAgain`, `AsksBeforeTheTurnOfTheSession` |
| CA-9 | `HubFollowingSleeper` (`lib/startup/`), `HubSearch`, `HubLocation` ; câblage dans `src/main.cpp` (sans test natif) | `test_hub_following_sleeper` : `AsksTheNetworkForTheHubEverySecondWhileWaiting`, `WaitsTheWholeDelayWhenNoHubAnswers`, `AdoptsTheHubThatAnswersFromAnotherAddressAndStopsWaiting`, `AdoptsTheHubThatAnswersWithAnotherPort`, `KeepsWaitingWhenTheKnownHubAnswers`, `ClosesTheSearchWhenTheWaitEnds`, `ClosesTheSearchOnceAHubIsAdopted`, `AsksAtOnceAtTheNextWaitEvenWithinASecondOfTheLastRequest`, `WaitsTheWholeDelayWhenItIsNotAMultipleOfASlice` |

Au démarrage, la socket est lue toutes les 100 ms (choix de Claude). Le port série écrit `Hub found at <adresse>:<port>.`. Reste à constater : un buzzer qui trouve le hub, et le hub lancé **après** le buzzer.

## Découpage proposé

1. **Hub** : `docs(specs)` puis `feat` de la réponse UDP (port 47 000) ; c'est le préalable.
2. **Firmware** : la découverte et son câblage, **faits** avec la tranche 5 de US-FW-024 (décision #262).

## Constats reportés

1. **Choix de Claude, à confirmer côté hub** : port 47 000, texte de la demande, forme de la réponse, 1 s entre deux demandes, 128 octets au plus. Rien de cela n'est observable en partie.
2. **Plusieurs hubs sur le même réseau** : le premier qui répond gagne (CA-5). Un seul hub par box : non traité. Pendant une coupure, le buzzer peut essayer l'autre, puis revenir au sien 15 s après au plus tôt (CA-8). *À rouvrir* si deux hubs doivent cohabiter (alors : nom du hub dans la réponse).
3. **Adresse du hub changée** (décision #274, remplace « jusqu'au redémarrage ») : suivie pendant une coupure (CA-8). Suivie aussi entre la recherche du démarrage et le premier login réussi (CA-9, décision #275) ; elle reste figée pendant un `POST` du login en cours (environ 10 s au pire, décision #282), l'adresse nouvelle n'étant lue qu'à l'essai suivant. Les `url` de sons et de photos portent l'adresse que le hub écrit, pas celle-ci.
4. **Écran pendant la recherche** : l'écran d'init (« Connexion… ») reste, sans libellé propre ; un buzzer qui ne trouve pas le hub ne le dit pas. *À rouvrir* au premier emprunt si l'attente intrigue (piste : « Recherche du hub… » sous « Connexion… »).
5. **Pare-feu de Windows** : le hub sur le PC de l'emprunteur doit recevoir l'UDP 47 000 et le TCP de son port HTTPS ; si le Wi-Fi de la maison est classé « public » dans Windows, Windows bloque par défaut. Hors firmware : à traiter dans la notice d'installation du hub (`quiz-live-server`).
6. **Diffusion et isolement des clients** : certaines box isolent les clients Wi-Fi entre eux (« isolement », réseau **invité** surtout) ; la diffusion et la réponse ne passent alors pas. *À constater* au premier essai chez un emprunteur ; parade : ne pas utiliser le réseau invité.
7. **Sécurité** : n'importe quelle machine du réseau peut répondre et se faire passer pour le hub ; le buzzer refuse alors son certificat et ne lui envoie rien (US-FW-025 CA-8), mais au démarrage il garde cette adresse et la réessaie sans fin (constat 3). Pendant une coupure, il peut passer à cette adresse, y être refusé, puis revenir au hub 15 s après au plus tôt (CA-8). Acceptable sur le Wi-Fi d'une maison (WPA2), cible « soirée entre proches ».

## Sources

Décisions #231, #235, #239 ; US-FW-005 (CA-3), US-FW-010 (CA-1), US-FW-022 (CA-7, CA-11, CA-18), US-FW-024 ; CDC §9 ; essai d'Olivier du 2026-12-18 sur Android (thread du projet) ; hub `quiz-live-server` lu à `main` le 2026-12-18 : aucun `dgram` dans `src/`, comptes des buzzers lus dans le `.env` (`seed.test.ts`).
