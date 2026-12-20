#ifndef CONFIGURATION_MAILBOX_H
#define CONFIGURATION_MAILBOX_H

#include <optional>
#include <string>
#include <utility>

// L'écriture `configuration` reçue par Bluetooth, déposée par la tâche Bluetooth et prise par la tâche principale (US-FW-024 CA-11).
class ConfigurationMailbox
{
private:
    std::optional<std::string> written;

public:
    void Deposit(const std::string &write)
    {
        written = write;
    }

    // L'écriture déposée, une seule fois ; aucune : sans valeur.
    std::optional<std::string> Take()
    {
        std::optional<std::string> taken = std::move(written);
        written.reset();
        return taken;
    }
};

#endif
