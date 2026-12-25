# Essai TLS à empreinte épinglée (US-FW-025, tranche 1)

Firmware jetable : le firmware joué entier, plus un client TLS (`WiFiClientSecure`, mbedTLS du framework 2.0.17) qui épingle l'empreinte SHA-256 du certificat du serveur.
Il mesure la flash (CI), le tas, la durée de la poignée de main, le refus d'une mauvaise empreinte et l'oubli des dates du certificat (US-FW-025, constats 1 et 3). Retiré à la tranche 4.

```sh
pio run -e esp32-tls-trial -t upload
pio device monitor -e esp32-tls-trial
```

Sur la CrowPanel Advance (Arduino 3.3.9, `NetworkClientSecure`, mbedTLS de l'ESP-IDF 5.5.4), le même code se construit avec l'env `esp32-advance-tls-trial` du projet à part (voir `boards/advance/platformio.ini`) :

```sh
pio run -d boards/advance -e esp32-advance-tls-trial -t upload
```

`TlsTrial.cpp` est démarré par le crochet `initVariant()` du framework, avant `setup()` : `src/main.cpp` n'est pas touché.

## Configuration lue

Dans la configuration enregistrée (`nvs`, espace `buzzer`, clé `configuration`, le bloc JSON de US-FW-022 CA-8) : `hubHost`, `hubFingerprint` (64 chiffres hexadécimaux, US-FW-025 CA-4) et `tlsPort` (champ d'essai : le port du serveur TLS ; sans lui, `hubPort`).
Le firmware normal ignore ce dernier champ et se connecte au Wi-Fi comme d'habitude ; l'essai attend le Wi-Fi.

## Contrat d'essai (provisoire), port série 115 200 bauds

- `TLS-TRIAL START`, puis `TLS-TRIAL FAILED NO-WIFI` ou `FAILED NO-CONFIGURATION` si l'essai ne peut pas jouer.
- `TLS-TRIAL TARGET <hôte>:<port> CLOCK_YEAR <année>` : l'année de l'horloge du buzzer (1970 sans heure réseau) ; `TLS-TRIAL HEAP_AT_START <octets> PSRAM_AT_START <octets>` : tas interne et PSRAM libres.
- `TLS-TRIAL STEP <nom> <begin|connecting|verifying|closing>` : progression de chaque cas, vidée aussitôt (la dernière ligne lue avant un plantage dit où).
- Trois cas, `pinned`, `wrong` (premier chiffre de l'empreinte changé), `pinned-again`, chacun sur deux lignes :
  `TLS-TRIAL CASE <nom> CONNECTED <0|1> VERIFIED <0|1> HANDSHAKE_MS <ms> HEAP_BEFORE <o> HEAP_DURING <o> MIN_FREE_DURING <o> PSRAM_BEFORE <o> PSRAM_DURING <o>`,
  puis `TLS-TRIAL CASE <nom> CLOSED HEAP_AFTER <o> MIN_FREE_EVER <o> RESPONSE_BYTES <n> PSRAM_AFTER <o>` (octets que le serveur renvoie après la requête ; 0 si rien n'est envoyé).
- Si et seulement si `VERIFIED 1`, le buzzer envoie `GET /tls-trial-<nom> HTTP/1.0` : le serveur (`openssl s_server -www`, qui répond à toute requête lue) ne doit **jamais** répondre au cas `wrong` : `RESPONSE_BYTES 0`.
- `TLS-TRIAL DONE`.
