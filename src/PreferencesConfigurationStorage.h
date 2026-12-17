#ifndef PREFERENCES_CONFIGURATION_STORAGE_H
#define PREFERENCES_CONFIGURATION_STORAGE_H

#include "ConfigurationStorage.h"

// La configuration du buzzer dans la partition `nvs`, par `Preferences` : un espace de noms, une clé, une chaîne (US-FW-022 CA-8, CA-17).
// `putString` écrit la chaîne jusqu'à son premier octet nul (le bloc JSON n'en a pas : ArduinoJson écrit `\u0000`) ; `getString` la relit jusqu'au même octet :
// rien ne peut suivre le bloc relu (constat 10).
class PreferencesConfigurationStorage : public ConfigurationStorage
{
public:
    std::optional<std::string> Read() override;
    void Write(const std::string &block) override;
};

#endif
