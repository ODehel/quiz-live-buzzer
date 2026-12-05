#ifndef SPEED_VERDICT_H
#define SPEED_VERDICT_H

// Ce que dit le bandeau d'état d'un résultat de rapidité (US-FW-013 CA-7 à CA-9) : validé, raté (ce buzzer a buzzé), ou question terminée (il n'a pas buzzé).
// Le texte du bandeau suit le verdict ; le dessin en tire la couleur (`BannerStyle`) sans relire le texte.
enum class SpeedVerdict
{
    Validated,
    Missed,
    Over
};

#endif
