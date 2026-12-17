#include <Preferences.h>
#include "PreferencesConfigurationStorage.h"

namespace
{
    // 15 caractères au plus chacun (limite de `nvs`).
    constexpr const char *Namespace = "buzzer";
    constexpr const char *Key = "configuration";
}

std::optional<std::string> PreferencesConfigurationStorage::Read()
{
    Preferences preferences;
    // En lecture seule, un espace de noms jamais écrit ne s'ouvre pas : aucune configuration (CA-9).
    if (!preferences.begin(Namespace, true))
        return std::nullopt;
    std::optional<std::string> block;
    if (preferences.isKey(Key))
    {
        const String text = preferences.getString(Key);
        block = std::string(text.c_str(), text.length());
    }
    preferences.end();
    return block;
}

void PreferencesConfigurationStorage::Write(const std::string &block)
{
    Preferences preferences;
    if (!preferences.begin(Namespace, false))
        return;
    // Une seule clé, écrite d'un coup (`nvs_set_str` puis `nvs_commit`) : l'ancien bloc ou le nouveau, jamais un mélange (CA-17).
    preferences.putString(Key, block.c_str());
    preferences.end();
}
