# Installer un buzzer sans compiler

Pour une CrowPanel Advance 5.0, révision V1.2, V1.3 ou V1.5, depuis un PC Windows. La même commande installe un buzzer neuf et
met à jour un buzzer déjà appairé, qui **garde son Wi-Fi et son compte**.

## 1. Préparer le dossier

1. Télécharger `buzzer-advance-X.Y.Z.zip` depuis la [dernière release](https://github.com/ODehel/quiz-live-buzzer/releases/latest),
   et l'extraire dans un dossier à soi.
2. Télécharger [esptool pour Windows](https://github.com/espressif/esptool/releases/download/v5.7.0/esptool-v5.7.0-windows-amd64.zip),
   l'outil d'Espressif qui écrit dans la carte, et copier son `esptool.exe` dans le même dossier.

Le dossier contient alors `esptool.exe` et quatre fichiers `.bin`.

## 2. Installer

Brancher **un seul** buzzer au PC par l'USB. Ouvrir PowerShell dans le dossier, puis :

```powershell
.\esptool.exe --chip esp32s3 write-flash 0x0 bootloader.bin 0x8000 partitions.bin 0x10000 firmware.bin 0x410000 littlefs.bin
```

`Hash of data verified.` s'affiche quatre fois, puis le buzzer redémarre.

- Buzzer déjà appairé : il rejoint le hub tout seul.
- Buzzer neuf : il affiche l'écran d'appairage. L'ajouter depuis Angular, « Buzzers > Ajouter ».

Pour revenir à une ancienne version, refaire la même chose avec le zip de sa release.

## 3. En cas de problème

| Ce qui se passe | Que faire |
|---|---|
| Aucun port trouvé | Changer de câble (certains ne font que charger), ou installer le pilote USB CH340 |
| La carte ne répond pas | Tenir `BOOT`, appuyer sur `RESET`, relâcher `BOOT`, relancer la commande |
| Repartir de zéro | `.\esptool.exe --chip esp32s3 erase-flash`, puis la partie 2. **Le Wi-Fi et le compte sont perdus** : il faut réappairer le buzzer |
