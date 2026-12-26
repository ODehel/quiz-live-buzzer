#ifndef HUB_ANSWER_H
#define HUB_ANSWER_H

#include <optional>
#include "DiscoverySocket.h"
#include "HubAddress.h"

inline std::optional<HubAddress> HubAddressIn(const Datagram &)
{
    return std::nullopt;
}

#endif
