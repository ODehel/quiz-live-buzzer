# US-FW-023 — Trouver le hub sur le réseau

- **Couche** : logique (`lib/startup/`) et adaptateur (`src/`, `WiFiUDP`)
- **Statut** : À implémenter. Rédigée le 2026-12-19 (`docs(specs): configure the buzzers from Angular over Bluetooth`, décision #239). Aucun code.
- **Dépend du hub** : **oui**, une réponse UDP nouvelle (section « Contrat attendu du hub »), à spécifier et coder dans `quiz-live-server` (corps de la PR, « À reporter dans quiz-live-server »). Sans elle, aucun buzzer ne trouve le hub : la tranche firmware qui câble cette US attend la PR hub.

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
4. l'**attente** sans fin tant qu'aucun hub ne répond (CA-7).

**Hors périmètre** : la réponse du hub (dépôt `quiz-live-server`) ; le pare-feu de Windows sur le PC de l'emprunteur (constat 5) ; une nouvelle découverte après une coupure en partie (constat 3) ; l'écran pendant la recherche (constat 4).

## Contrat attendu du hub

Choix de Claude (constats reportés d'office : démarrage, hors partie jouée), à confirmer par la session `docs(specs)` du hub, qui fait foi une fois écrite :

- **Port UDP de découverte** : **47 000**, fixe et identique pour tous (le port HTTP du hub, lui, est réglable et c'est justement ce que la réponse apprend au buzzer).
- **Demande** (buzzer → diffusion `255.255.255.255:47000`) : les 13 octets ASCII `BUZZOLIVE?HUB`, rien d'autre.
- **Réponse** (hub → adresse et port **source** de la demande, en unicast) : un objet JSON d'une ligne, `{"service":"buzzolive-hub","port":<port HTTP du hub>}`, 128 octets au plus. L'**adresse du hub** est l'adresse **source** du paquet de réponse : le hub n'écrit pas son adresse (il peut en avoir plusieurs).
- Le hub ne répond à rien d'autre sur ce port.

## Critères d'acceptance

| # | Étiquette | Critère | Résultat attendu |
|---|---|---|---|
| CA-1 | logique (décision) et adaptateur (`WiFiUDP`) | Le Wi-Fi est connecté (US-FW-022 CA-11) et le buzzer n'a pas encore d'adresse de hub | Il ouvre d'abord **une** socket UDP sur un port local (`WiFiUDP::begin`), pour recevoir la réponse en unicast, puis diffuse la demande (13 octets `BUZZOLIVE?HUB`) vers `255.255.255.255:47000`, depuis un port local quelconque, **avant** tout login (US-FW-005 CA-3) |
| CA-2 | logique | Aucune réponse valide n'est arrivée **1 s** après la dernière demande | Il diffuse à nouveau la demande ; une demande par seconde au plus |
| CA-3 | logique | Un paquet arrive en réponse | Il est **valide** si c'est, en 128 octets au plus, **un seul** objet JSON (blancs JSON permis autour, dont un `\n` final ; tout autre octet après l'objet : invalide) dont `service` vaut exactement la chaîne `buzzolive-hub` et dont `port` est un **nombre entier JSON** de **1 à 65535** (`3000.0`, `"3000"` : invalides) ; les autres clés sont **ignorées**. Le buzzer retient alors l'**adresse source** du paquet et ce port, et cesse de diffuser |
| CA-4 | logique | Un paquet invalide arrive (autre texte, JSON illisible, `service` différent, `port` absent, non entier ou hors bornes, plus de 128 octets) | Il est **ignoré** : ni adresse retenue, ni message, ni arrêt des demandes |
| CA-5 | logique | Plusieurs réponses valides arrivent | La **première** lue est retenue, les autres sont ignorées (un seul hub par réseau, constat 2) |
| CA-6 | logique | Une adresse est retenue | Le login (`POST http://<adresse>:<port>/api/v1/token`, US-FW-005 CA-3) et le WebSocket (`ws://<adresse>:<port>/ws`) utilisent **cette** adresse et ce port, jusqu'au prochain redémarrage ; aucun hôte ni port n'est lu dans la configuration enregistrée (US-FW-022 CA-7) ni compilé (US-FW-022 CA-18) |
| CA-7 | logique | Aucun hub ne répond | Le buzzer **réessaie sans fin** (CA-2), `setup()` restant bloquant (dette « `setup()` bloquant pendant l'init »). Si le **Wi-Fi tombe** pendant la recherche, il revient à l'attente du Wi-Fi (US-FW-022 CA-11), puis reprend la recherche, comme le login (CDC §9 : il tente indéfiniment, sans jamais s'éliminer) ; il n'entre pas en mode configuration pour autant (rien à y saisir pour le hub). L'écran d'init reste (US-FW-010 CA-1) |

**Preuves attendues** (session de code) : la logique (demande, rythme, lecture de la réponse, choix de la première, adresse transmise au login et au WebSocket) en `lib/startup/`, testée en natif avec un port UDP et une horloge simulés ; l'adaptateur `WiFiUDP` de `src/` compilé par la CI ; le contrôle à la main sur le Basic avec le hub de la PR hub (hub sur un PC branché à la box, buzzer qui trouve le hub sans saisie ; hub lancé **après** le buzzer : il le trouve dès qu'il répond).

## Découpage proposé

1. **Hub** : `docs(specs)` puis `feat` de la réponse UDP (port 47 000) ; c'est le préalable.
2. **Firmware** `chore(startup)` : la découverte en `lib/startup/` (CA-1 à CA-5, CA-7), dormante, testée en natif.
3. **Firmware** `feat(config)` : le câblage (`WiFiUDP`, CA-6) ; voir le lot de US-FW-024 pour l'ordre avec l'appairage Bluetooth ; **mesurer la flash** (le Basic est à 74,9 %).

## Constats reportés

1. **Choix de Claude, à confirmer côté hub** : port 47 000, texte de la demande, forme de la réponse, 1 s entre deux demandes, 128 octets au plus. Rien de cela n'est observable en partie.
2. **Plusieurs hubs sur le même réseau** : le premier qui répond gagne (CA-5). Un seul hub par box : non traité. *À rouvrir* si deux hubs doivent cohabiter (alors : nom du hub dans la réponse).
3. **Adresse retenue jusqu'au redémarrage** (CA-6) : une coupure du WebSocket en partie (US-FW-005, US-FW-015) reprend vers la même adresse, sans nouvelle découverte. Si le PC change d'adresse en cours de soirée (bail DHCP de la box), il faut rallumer les buzzers. *À rouvrir* si c'est constaté.
4. **Écran pendant la recherche** : l'écran d'init (« Connexion… ») reste, sans libellé propre ; un buzzer qui ne trouve pas le hub ne le dit pas. *À rouvrir* au premier emprunt si l'attente intrigue (piste : « Recherche du hub… » sous « Connexion… »).
5. **Pare-feu de Windows** : le hub sur le PC de l'emprunteur doit recevoir l'UDP 47 000 et le TCP de son port HTTP ; si le Wi-Fi de la maison est classé « public » dans Windows, Windows bloque par défaut. Hors firmware : à traiter dans la notice d'installation du hub (`quiz-live-server`).
6. **Diffusion et isolement des clients** : certaines box isolent les clients Wi-Fi entre eux (« isolement », réseau **invité** surtout) ; la diffusion et la réponse ne passent alors pas. *À constater* au premier essai chez un emprunteur ; parade : ne pas utiliser le réseau invité.
7. **Sécurité** : n'importe quelle machine du réseau peut répondre et se faire passer pour le hub ; le buzzer lui enverrait son compte et son mot de passe en HTTP clair (dette « Login et page de configuration en HTTP clair »). Acceptable sur le Wi-Fi d'une maison (WPA2), cible « soirée entre proches ».

## Sources

Décisions #231, #235, #239 ; US-FW-005 (CA-3), US-FW-010 (CA-1), US-FW-022 (CA-7, CA-11, CA-18), US-FW-024 ; CDC §9 ; essai d'Olivier du 2026-12-18 sur Android (thread du projet) ; hub `quiz-live-server` lu à `main` le 2026-12-18 : aucun `dgram` dans `src/`, comptes des buzzers lus dans le `.env` (`seed.test.ts`).
