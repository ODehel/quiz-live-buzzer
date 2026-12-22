# Sonde du déchirement de l'écran au clignotement et au chrono

Firmware jetable (décisions #244, #245 et #247), pour le CrowPanel 5" **Basic** : il chronomètre les redessins partiels du jeu (le clignotement d'une carte et le chrono de l'en-tête,
US-FW-011 CA-15) et montre si l'écran s'y décale ou s'y dédouble (« déchirement »), Wi-Fi coupé, Wi-Fi connecté au repos, puis Wi-Fi sous un flot UDP envoyé par le PC. Il est retiré quand la mesure aura confirmé le correctif du déchirement (décision #248, dette « Clignotement : l'écran entier se déchire à
chaque phase » de `DEBTS.md`).

```sh
pio run -e esp32-tearing-probe -t upload
pio device monitor -e esp32-tearing-probe
```

Après la mesure, reflasher le firmware normal : `pio run -e esp32 -t upload`.

`TearingProbe.cpp` remplace `src/main.cpp` (exclu de l'env) et reprend sans les changer `src/Lgfx.h`, `src/GfxScreen.h` et les adaptateurs du Wi-Fi du firmware normal
(`PreferencesConfigurationStorage`, `ArduinoWifiStation`, `ArduinoClock`, `ArduinoSleeper`). Ni hub, ni tactile, ni bouton : la sonde dessine, chronomètre, jette le flot UDP
et écrit sur le port série. Sa logique pure (ordre, paliers, lignes, Wi-Fi par les ports de `lib/`) est dans `ProbePlan.h`, testée en natif par `test/test_tearing_probe`.
Ce qu'elle partage avec la sonde de l'Advance (`tools/shift-probe/`) est dans `tools/probe-common/` : `ProbeBasics.h` (logique pure), `ProbeDevice.h` (code de la carte).

## Wi-Fi

- **Le Wi-Fi déjà enregistré** dans le buzzer : la configuration gardée par le firmware normal dans la partition `nvs` (espace `buzzer`, clé `configuration`), lue par
  `ConfigurationStore::Load` comme au démarrage normal (six champs validés). Elle est **relue, jamais écrite** ; rien à saisir.
- **Rejoint comme le firmware normal** : `WiFi.persistent(false)` avant tout (le pilote garde ses réglages en RAM, `WIFI_STORAGE_RAM`, il n'écrit rien dans `nvs`), puis
  `StationConnection` : `WiFi.begin(ssid, mot de passe)` (station), état relu toutes les 100 ms, **30 s au plus**. Aucun autre réglage : ni mode explicite, ni sommeil du
  modem (défaut du framework 2.0.17 : `WIFI_PS_MIN_MODEM`), ni puissance d'émission, ni nom d'hôte.
- **Flot UDP** : une fois connectée, la sonde écoute sur le port **47474** (`WiFiUDP`). Une tâche FreeRTOS (cœur 0, celui du pilote Wi-Fi ; priorité 1) lit et jette les
  datagrammes en continu, pauses comprises, et compte leurs octets. Un datagramme est lu sur **1 460 octets au plus** (`WiFiUDP::parsePacket`, framework 2.0.17) : le
  reste est perdu et non compté. Le script envoie donc des datagrammes de 1 460 octets ou moins (conseillé : 1 400).

## Déroulé

1. Démarrage : `PROBE START 15000000`, la fréquence de pixel du Basic (celle de `src/Lgfx.h`, non changée). Wi-Fi coupé (jamais démarré).
2. Palier **`off`** : pause + S1, pause + S4, pause + S5.
3. **Connexion** au Wi-Fi enregistré (écran « Connexion au Wi-Fi »), 30 s au plus.
   - Succès : la sonde écoute sur le port 47474, puis écrit `PROBE WIFI <ip> rssi=<dBm>`.
   - Échec : `PROBE ERROR WIFI no-config` (aucune configuration enregistrée, illisible ou invalide) ou `PROBE ERROR WIFI no-connection` (pas connectée en 30 s), puis
     `PROBE DONE`, écran « Fin de la mesure · Wi-Fi non rejoint » ; plus aucune ligne.
4. Palier **`idle`** : pause + S1, pause + S4, pause + S5 (connectée, aucun trafic attendu).
5. Palier **`traffic`** : pause + S1, pause + S4, pause + S5. Le script envoie le flot UDP vers `<ip>:47474` (≈ 1 Mo/s) **avant** l'octet de départ de S1 `traffic` et jusqu'après
   `PROBE END S5 traffic`.
6. `PROBE DONE`, écran « Fin de la mesure ».

Neuf passages, une seule mise sous tension : plus de redémarrage. Une mise sous tension, un appui sur RST ou une ouverture du port qui réinitialise la carte (DTR/RTS) font
tout repartir de `PROBE START`.

Les trois scénarios, chacun 10 s, une action toutes les 500 ms (20 actions) :

| Scénario | Écran pendant les 10 s | Action toutes les 500 ms |
| --- | --- | --- |
| **S1** vrai clignotement | Un vote réel dessiné par `GfxScreen` : bandeau du haut (`quiz_buzzer_02`), en-tête « S1 · <palier> » (par ex. « S1 · Wi-Fi + trafic »), quatre propositions, la zone D (en bas à droite) en évidence | `RedrawHighlightedZone` de la zone D, en alternant éteinte et allumée (la 1re action éteint, la 20e rallume) : exactement le redessin du clignotement en partie |
| **S4** chrono seul | L'écran réel des propositions : bandeau du haut, en-tête « S4 · <palier> » et son chrono (20 s sur 20), quatre propositions | `RedrawCountdown` à la seconde suivante : 19, 18, … 0 (rose de 5 à 0) ; seule la région du chrono (118 × 45 px) est redessinée |
| **S5** chrono et clignotement ensemble | Un vote réel, la zone **B** choisie, et son chrono (20 s sur 20) : l'étiquette « Ton choix » passe devant le chrono | Le pire cas d'un tour de jeu, dans la même mesure : `RedrawCountdown` à la seconde suivante, puis `RedrawHighlightedZone` de la zone B dans l'autre phase (la 1re action éteint) |

Le palier s'écrit sur l'écran « Wi-Fi coupé », « Wi-Fi connecté au repos » ou « Wi-Fi + trafic ». À regarder sur la vidéo : le bandeau du haut et les cartes qui ne changent pas. Un
décalage ou un dédoublement de tout l'écran pendant un scénario est le déchirement ; en S1, seule la zone D doit changer ; en S4, seul le chrono ; en S5, le chrono et la zone B.

S2 (copie en PSRAM hors image) et S3 (envoi plein écran d'un sprite) sont retirés, leurs résultats sont consignés (décision #245). La grille du bas n'est plus que sur les écrans de pause.
Aucun seuil de durée n'est fixé : la durée se consigne, elle ne s'asserte pas.

## Pause

Avant chaque scénario : écran « Pause · <palier> » / « Prochain : S1 · vrai clignotement » (par ex. « Pause · Wi-Fi + trafic »), la sonde jette les octets série déjà
reçus, écrit `PROBE WAIT <S> <palier>`, puis attend sans limite de temps **un octet quelconque** sur le port série (conseillé : `\n`). Dès qu'il arrive, elle attend 50 ms,
jette tout ce qui est arrivé entre-temps (le reste d'une ligne comme `O\r\n`) et lance le scénario. Le flot UDP, lui, continue d'être jeté pendant la pause.

Pour le script : envoyer l'octet **après** avoir lu la ligne `PROBE WAIT` (un octet envoyé avant est jeté) ; le contenu de l'octet n'est pas lu. Le script pose ses questions
O/N quand il veut, avant d'envoyer l'octet : la sonde l'attend sur l'écran « Pause ».

## Lignes du port série

115 200 bauds. Chaque ligne de la sonde commence par `PROBE ` ; champs séparés par une espace ; fin de ligne `\r\n` (`Serial.println`). Toute autre ligne (sortie du ROM au
démarrage, journaux du framework et du Wi-Fi) est à ignorer. `<S>` vaut `S1`, `S4` ou `S5` ; `<palier>` vaut `off`, `idle` ou `traffic` ; les durées sont en microsecondes,
entières.

| Ligne | Quand |
| --- | --- |
| `PROBE START <fréquence>` | Au démarrage, une fois (`15000000`) |
| `PROBE WAIT <S> <palier>` | Avant chaque scénario : la sonde attend un octet |
| `PROBE BEGIN <S> <palier>` | Début du scénario (l'octet est reçu) ; le compte des octets UDP repart de 0 |
| `PROBE STEP <S> <palier> i=<n> us=<durée>` | Après chaque action, `n` de 1 à 20, `durée` = durée de l'action seule |
| `PROBE END <S> <palier> n=<nombre> min=<durée> max=<durée> avg=<durée> rx=<octets>` | Fin du scénario : nombre d'actions (20), plus courte, plus longue, moyenne arrondie vers le bas, octets UDP reçus depuis `BEGIN` (0 hors trafic attendu) |
| `PROBE WIFI <ip> rssi=<dBm>` | Après le palier `off`, le Wi-Fi rejoint : adresse IPv4 pointée (destination du flot), puissance reçue (entier négatif) |
| `PROBE ERROR WIFI <raison>` | `no-config` ou `no-connection` : le Wi-Fi n'est pas rejoint, suivie de `PROBE DONE` |
| `PROBE DONE` | Fin de la mesure, plus aucune ligne |

Expressions régulières (une par ligne, ancrées) :

```text
^PROBE START (\d+)$
^PROBE WAIT (S[145]) (off|idle|traffic)$
^PROBE BEGIN (S[145]) (off|idle|traffic)$
^PROBE STEP (S[145]) (off|idle|traffic) i=(\d+) us=(\d+)$
^PROBE END (S[145]) (off|idle|traffic) n=(\d+) min=(\d+) max=(\d+) avg=(\d+) rx=(\d+)$
^PROBE WIFI (\d+\.\d+\.\d+\.\d+) rssi=(-?\d+)$
^PROBE ERROR WIFI (no-config|no-connection)$
^PROBE DONE$
```

Ordre attendu : `START`, [`WAIT S1 off`, `BEGIN`, 20 `STEP`, `END`], [S4 `off`], [S5 `off`], `WIFI`, [S1 `idle`], [S4 `idle`], [S5 `idle`], [S1 `traffic`], [S4 `traffic`], [S5 `traffic`], `DONE`.

Exemple (durées, adresse et octets inventés pour l'illustration) :

```text
PROBE START 15000000
PROBE WAIT S1 off
PROBE BEGIN S1 off
PROBE STEP S1 off i=1 us=36123
…
PROBE STEP S1 off i=20 us=36010
PROBE END S1 off n=20 min=35980 max=36250 avg=36100 rx=0
PROBE WAIT S4 off
…
PROBE END S5 off n=20 min=… max=… avg=… rx=0
PROBE WIFI 192.168.1.42 rssi=-61
PROBE WAIT S1 idle
…
PROBE END S5 idle n=20 min=… max=… avg=… rx=0
PROBE WAIT S1 traffic
…
PROBE END S1 traffic n=20 min=… max=… avg=… rx=9800000
…
PROBE END S5 traffic n=20 min=… max=… avg=… rx=…
PROBE DONE
```

## Cadence et effet de la sonde sur la mesure

- Les actions d'un scénario partent à 500 ms, 1 000 ms, … 10 000 ms après `BEGIN` (`vTaskDelayUntil`) ; une action de plus de 500 ms décale les suivantes.
- La tâche qui jette le flot tourne sur le cœur 0, pas sur celui qui dessine et chronomètre (`loopTask`, cœur 1). Elle ajoute pourtant à la mesure : du temps CPU sur le
  cœur 0 et une copie de chaque datagramme (`parsePacket` alloue 1 460 octets et un tampon par datagramme, a priori en RAM interne : petites allocations), en plus du
  pilote Wi-Fi et de lwIP, qui tournent aussi dans le vrai firmware. Ce que la PSRAM voit de ce trafic (tampons du Wi-Fi et de lwIP) dépend du framework et n'est pas mesuré.
- La tâche n'est lancée qu'une fois le Wi-Fi rejoint : elle tourne en `idle` et `traffic`, pas en `off`, et interroge le socket toutes les 1 ms (`parsePacket` alloue et
  libère 1 460 octets même sans datagramme) ; l'écart off/idle mesure donc « Wi-Fi + tâche », pas le Wi-Fi seul, l'écart idle/traffic ne compare que le trafic.
- Une mesure complète dure environ 9 × 10,5 s, plus la connexion (30 s au plus) et les pauses.
