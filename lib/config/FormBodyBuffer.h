#ifndef FORM_BODY_BUFFER_H
#define FORM_BODY_BUFFER_H

#include <cstddef>
#include <string>

class FormBodyBuffer
{
private:
    std::string kept;

public:
    void Start(size_t announcedLength)
    {
    }

    void Append(const char *data, size_t size)
    {
        kept.append(data, size);
    }

    const std::string &Text() const
    {
        return kept;
    }
};

#endif
