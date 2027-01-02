#ifndef RANDOM_SOURCE_H
#define RANDOM_SOURCE_H

#include <cstddef>

// Le hasard (US-FW-014 CA-3) : la logique ne tire pas elle-même, un test impose le tirage.
class RandomSource
{
public:
    virtual ~RandomSource() = default;

    // Un entier de 0 à `count` - 1, chacun avec la même chance ; `count` vaut au moins 1.
    virtual size_t Below(size_t count) = 0;
};

#endif
