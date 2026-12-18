#include <Arduino.h>
#include "EspRestarter.h"

void EspRestarter::Restart()
{
    ESP.restart();
}
