# Essai NimBLE (US-FW-024, tranche 1)

Firmware jetable (décision #242) : le firmware joué entier, plus NimBLE-Arduino 1.4.3 et une annonce Bluetooth minimale, pour mesurer la flash
et contrôler à la main, avec Chrome, l'annonce, la MAC Bluetooth et l'écriture longue de 512 octets. Retiré à la tranche 5.

```sh
pio run -e esp32-nimble-trial -t upload
pio device monitor -e esp32-nimble-trial
```

`NimbleTrial.cpp` est démarré par le crochet `initVariant()` du framework, avant `setup()` : `src/main.cpp` n'est pas touché.

## Contrat d'essai (provisoire)

- Port série, 115 200 bauds, au démarrage : `NIMBLE-TRIAL BT-MAC AA:BB:CC:DD:EE:FF`, puis `NIMBLE-TRIAL ADVERTISING BuzzOLive-XXXX`
  (XXXX : 4 derniers chiffres hexadécimaux de cette MAC ; `NIMBLE-TRIAL ADVERTISING FAILED` si l'annonce n'a pas démarré).
- Annonce permanente (relancée à chaque déconnexion) : drapeaux et UUID du service ; nom dans la réponse au scan.
- Service `17ace2bd-4c65-40e8-a56d-1dd6de2d238e` :
  - `configuration` `7417d50b-571b-4fe2-bf14-79ebb731c87c` : écriture avec réponse, 512 octets au plus (écriture longue acceptée) ;
  - `result` `197ff8e6-fb4e-408b-b87c-1b15e1fa4266` : lecture et notification ; après chaque écriture, `{"received":N}` (N octets reçus),
    notifié, et `NIMBLE-TRIAL RECEIVED N` sur le port série. La notification part **avant** la réponse à l'écriture (elle est émise
    depuis le rappel d'écriture) : le client s'abonne à `result` avant d'écrire, sinon il la manque (il peut encore la lire).
