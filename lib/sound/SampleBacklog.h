#ifndef SAMPLE_BACKLOG_H
#define SAMPLE_BACKLOG_H

#include <cstddef>

// Le port des échantillons écrits à la sortie que le haut-parleur n'a pas encore joués, tel que le lecteur de son le lit
// (US-FW-021 CA-3, CA-12) : un son n'est fini qu'une fois ce qui attend joué ; un son coupé jette ce qui attend (CA-5, CA-6) ;
// chaque tour pousse ce qui attend vers le haut-parleur.
class SampleBacklog
{
public:
    virtual ~SampleBacklog() = default;

    virtual size_t PendingSamples() const = 0;

    // Jette les échantillons en attente : plus rien ne s'en joue, `PendingSamples` rend 0 ensuite.
    virtual void Discard() = 0;

    // Un tour de `loop()` : pousse vers le haut-parleur ce qu'il prend sans bloquer (CA-10).
    virtual void Advance() = 0;

    // Plus aucun échantillon du son ne viendra : ce qui attend encore sa réserve se joue. Sans effet si rien n'attend, ou si le son
    // se joue déjà.
    virtual void Finish() = 0;
};

#endif
