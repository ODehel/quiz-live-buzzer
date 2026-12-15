# Copie du protocole du hub

`messages.json` est une **copie** de `docs/protocol/messages.json` du hub (`ODehel/quiz-live-server`, branche main) : les messages de référence que le hub
envoie et accepte, dans le format décrit par le README du hub.

- **CI, job `protocol-drift`** : télécharge le fichier de main du hub et le compare à cette copie (JSON, clés triées). Une différence rend le job rouge, à la prochaine PR ou au prochain push sur main du firmware (aucun déclencheur planifié).
- **Tests natifs, `test/test_protocol`** : chaque message adressé à un buzzer passe par `MessageDeserializer` (type classé lu ou ignoré, chaque champ classé,
  champs lus égaux à ceux de l'exemple), chaque message envoyé par un buzzer est comparé à ce que produit `MessageSerializer`. Un type ou un champ nouveau
  fait échouer les tests tant qu'il n'est pas classé dans le test. Les messages adressés à l'admin (dont `buzzer_connected`) sont hors périmètre.

## Mettre à jour la copie

```sh
curl --fail --location --output docs/protocol/messages.json \
  https://raw.githubusercontent.com/ODehel/quiz-live-server/main/docs/protocol/messages.json
pio test -e native -f test_protocol
```

Le test rouge dit quoi classer ou adapter ; le fichier se copie tel quel, jamais à la main.
