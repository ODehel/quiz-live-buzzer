#include <Arduino.h>
#include "EspRandomSource.h"

uint32_t EspRandomSource::Next()
{
    return esp_random();
}
