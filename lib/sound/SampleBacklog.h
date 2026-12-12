#ifndef SAMPLE_BACKLOG_H
#define SAMPLE_BACKLOG_H

#include <cstddef>

// Le port des échantillons écrits à la sortie que le haut-parleur n'a pas encore joués, tel que le lecteur de son le lit
// (US-FW-021 CA-3, CA-12) : un son n'est fini qu'une fois ce qui attend joué.
class SampleBacklog
{
public:
    virtual ~SampleBacklog() = default;

    virtual size_t PendingSamples() const = 0;
};

#endif
