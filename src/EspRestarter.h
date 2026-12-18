#ifndef ESP_RESTARTER_H
#define ESP_RESTARTER_H

#include "Restarter.h"

// `ESP.restart()`, qui ne revient pas : demandé par la page 2 s après l'enregistrement (US-FW-022 CA-16).
class EspRestarter : public Restarter
{
public:
    void Restart() override;
};

#endif
