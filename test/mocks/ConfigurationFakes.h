#ifndef CONFIGURATION_FAKES_H
#define CONFIGURATION_FAKES_H

#include <optional>
#include <string>
#include "BuzzerConfiguration.h"
#include "ConfigurationStorage.h"
#include "Restarter.h"

// Une configuration dont les six champs sont dans leurs bornes (US-FW-022 CA-7).
inline BuzzerConfiguration ValidConfiguration()
{
    return BuzzerConfiguration{"Maison", "wifi-secret", "192.168.1.183", 3000, "quiz_buzzer_01", "account-secret"};
}

inline bool operator==(const BuzzerConfiguration &left, const BuzzerConfiguration &right)
{
    return left.wifiSsid == right.wifiSsid && left.wifiPassword == right.wifiPassword && left.hubHost == right.hubHost && left.hubPort == right.hubPort &&
           left.accountName == right.accountName && left.accountPassword == right.accountPassword;
}

// Le stockage d'un seul bloc, en mémoire : le test lit ou remplace le bloc enregistré.
class FakeConfigurationStorage : public ConfigurationStorage
{
public:
    std::optional<std::string> block;
    int writeCount = 0;

    std::optional<std::string> Read() override
    {
        return block;
    }

    void Write(const std::string &newBlock) override
    {
        block = newBlock;
        ++writeCount;
    }
};

// Compte les redémarrages demandés.
class FakeRestarter : public Restarter
{
public:
    int restartCount = 0;

    void Restart() override
    {
        ++restartCount;
    }
};

#endif
