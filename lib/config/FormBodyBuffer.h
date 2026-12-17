#ifndef FORM_BODY_BUFFER_H
#define FORM_BODY_BUFFER_H

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include "ConfigurationPage.h"

// Le corps d'un formulaire reçu par morceaux (US-FW-022 CA-15, constat 16) : le `WebServer` d'Arduino lit tout le corps jusqu'à `Content-Length` ;
// rien n'en est gardé si la taille annoncée dépasse 1 024 octets, et jamais plus de 1 025 octets sinon, quel que soit le nombre de morceaux.
class FormBodyBuffer
{
private:
    std::string kept;
    // Les octets que le corps en cours peut occuper en tout, `KeptBytes` ; 0 quand la taille annoncée dépasse la borne.
    size_t capacity = 0;

    // Un octet de plus que la borne du formulaire : `ConfigurationPage::Post` voit qu'il dépasse et le refuse.
    static constexpr size_t KeptBytes = ConfigurationPage::MaxFormBytes + 1;

public:
    // Un nouveau corps, de la taille annoncée par `Content-Length`.
    void Start(size_t announcedLength)
    {
        kept.clear();
        capacity = announcedLength > ConfigurationPage::MaxFormBytes ? 0 : KeptBytes;
    }

    void Append(const char *data, size_t size)
    {
        kept.append(data, std::min(size, capacity - kept.size()));
    }

    // Le corps reçu, une seule fois : le tampon est vide ensuite et ne garde rien jusqu'au prochain `Start`.
    std::string Take()
    {
        std::string taken = std::move(kept);
        kept.clear();
        capacity = 0;
        return taken;
    }

    const std::string &Text() const
    {
        return kept;
    }
};

#endif
