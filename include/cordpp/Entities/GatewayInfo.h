#ifndef CORDPP_ENTITIES_GATEWAYINFO_H
#define CORDPP_ENTITIES_GATEWAYINFO_H

#include <string>

namespace cordpp
{
    struct GatewayInfo {
        std::string Url;
        friend bool operator==(const GatewayInfo&, const GatewayInfo&) = default;
    };
}

#endif