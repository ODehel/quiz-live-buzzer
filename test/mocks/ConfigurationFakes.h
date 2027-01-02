#ifndef CONFIGURATION_FAKES_H
#define CONFIGURATION_FAKES_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "BuzzerConfiguration.h"
#include "ConfigurationStorage.h"
#include "Restarter.h"
#include "TaskLock.h"

// L'empreinte SHA-256 du certificat d'un hub, comme il la publie : 64 chiffres hexadécimaux en minuscules (US-FW-025 CA-4).
inline const std::string HubFingerprint = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

// Une configuration dont les champs sont valides (US-FW-022 CA-7, US-FW-025 CA-4), jamais réglée en personnage : masculin (US-FW-014 CA-9).
inline BuzzerConfiguration ValidConfiguration()
{
    return BuzzerConfiguration{"Maison", "wifi-secret", "quiz_buzzer_01", "account-secret", HubFingerprint};
}

inline bool operator==(const BuzzerConfiguration &left, const BuzzerConfiguration &right)
{
    return left.wifiSsid == right.wifiSsid && left.wifiPassword == right.wifiPassword && left.accountName == right.accountName &&
           left.accountPassword == right.accountPassword && left.hubFingerprint == right.hubFingerprint && left.character == right.character;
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

// Le verrou entre la tâche Bluetooth et la tâche principale, joué dans une seule tâche, chaque simulation une seule fois :
// `beforeLock` simule l'autre tâche, qui tenait le verrou et finit son passage avant que `lock` ne rende la main ;
// `afterUnlock` simule l'autre tâche, qui attendait le verrou et passe dès qu'il est rendu.
class FakeTaskLock : public TaskLock
{
private:
    static void RunOnce(std::function<void()> &otherTask)
    {
        if (!otherTask)
            return;
        const std::function<void()> once = std::move(otherTask);
        otherTask = nullptr;
        once();
    }

public:
    std::function<void()> beforeLock;
    std::function<void()> afterUnlock;

    void lock() override
    {
        RunOnce(beforeLock);
    }

    void unlock() override
    {
        RunOnce(afterUnlock);
    }
};

#endif
