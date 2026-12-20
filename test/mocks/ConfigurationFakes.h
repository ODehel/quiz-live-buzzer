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
#include "RandomSource.h"
#include "Restarter.h"
#include "TaskLock.h"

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

// Rend les nombres donnés, dans l'ordre, puis recommence.
class SequenceRandomSource : public RandomSource
{
private:
    std::vector<uint32_t> values;
    size_t next = 0;

public:
    explicit SequenceRandomSource(std::vector<uint32_t> values) : values(std::move(values))
    {
    }

    uint32_t Next() override
    {
        const uint32_t value = values[next];
        next = (next + 1) % values.size();
        return value;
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
