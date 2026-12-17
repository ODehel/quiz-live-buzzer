#ifndef FORM_BODY_BUFFER_H
#define FORM_BODY_BUFFER_H

#include <algorithm>
#include <cstddef>
#include <string>
#include "ConfigurationPage.h"

class FormBodyBuffer
{
private:
    std::string kept;

    // Un octet de plus que la borne du formulaire : `ConfigurationPage::Post` voit qu'il dépasse et le refuse.
    static constexpr size_t KeptBytes = ConfigurationPage::MaxFormBytes + 1;

public:
    void Start(size_t announcedLength)
    {
    }

    void Append(const char *data, size_t size)
    {
        kept.append(data, std::min(size, KeptBytes - kept.size()));
    }

    const std::string &Text() const
    {
        return kept;
    }
};

#endif
