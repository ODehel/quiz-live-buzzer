#ifndef RETAINED_ZONES_ERASER_H
#define RETAINED_ZONES_ERASER_H

// Efface les propositions que l'écran retient pour la question en cours (US-FW-013 CA-6) : `LcdRenderer` le demande à l'`auth_success` d'une connexion, à chaque `question_open` et à chaque `question_title` rendus
// (décision #212),
// `RetainingScreen` les retient et les efface.
class RetainedZonesEraser
{
public:
    virtual ~RetainedZonesEraser() = default;
    virtual void EraseRetainedZones() = 0;
};

#endif
