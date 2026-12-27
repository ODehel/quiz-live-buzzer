#ifndef ESP_RESTARTER_H
#define ESP_RESTARTER_H

#include "Restarter.h"

// `ESP.restart()`, qui ne revient pas : demandé 2 s après l'enregistrement d'une configuration (US-FW-024 CA-4).
class EspRestarter : public Restarter
{
public:
    void Restart() override;
};

#endif
