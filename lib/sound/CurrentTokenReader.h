#ifndef CURRENT_TOKEN_READER_H
#define CURRENT_TOKEN_READER_H

#include <string>

// Le port qui donne le jeton courant du buzzer, le dernier accepté par le hub (US-FW-021 CA-12, constat 11).
class CurrentTokenReader
{
public:
    virtual ~CurrentTokenReader() = default;
    virtual std::string CurrentToken() const = 0;
};

#endif
