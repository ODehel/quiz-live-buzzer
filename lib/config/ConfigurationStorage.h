#ifndef CONFIGURATION_STORAGE_H
#define CONFIGURATION_STORAGE_H

#include <optional>
#include <string>

// La configuration enregistrée en un seul bloc, sous une seule clé (partition `nvs` en production, US-FW-022 CA-8).
// L'écriture d'une clé est atomique : un bloc lu est l'ancien ou le nouveau, jamais un mélange (CA-17).
class ConfigurationStorage
{
public:
    virtual ~ConfigurationStorage() = default;
    // Aucun bloc enregistré : sans valeur.
    virtual std::optional<std::string> Read() = 0;
    virtual void Write(const std::string &block) = 0;
};

#endif
