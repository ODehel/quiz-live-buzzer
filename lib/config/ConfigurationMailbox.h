#ifndef CONFIGURATION_MAILBOX_H
#define CONFIGURATION_MAILBOX_H

#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include "TaskLock.h"

// L'écriture `configuration` reçue par Bluetooth, déposée par la tâche Bluetooth et prise par la tâche principale (US-FW-024 CA-11).
class ConfigurationMailbox
{
private:
    TaskLock &taskLock;
    std::optional<std::string> written;

public:
    explicit ConfigurationMailbox(TaskLock &taskLock) : taskLock(taskLock)
    {
    }

    // Appelé par la tâche Bluetooth : remplace l'écriture qui n'a pas encore été prise.
    void Deposit(const std::string &write)
    {
        const std::lock_guard<TaskLock> guard(taskLock);
        written = write;
    }

    // Appelé par la tâche principale : l'écriture déposée, une seule fois ; aucune : sans valeur.
    std::optional<std::string> Take()
    {
        const std::lock_guard<TaskLock> guard(taskLock);
        std::optional<std::string> taken = std::move(written);
        written.reset();
        return taken;
    }
};

#endif
