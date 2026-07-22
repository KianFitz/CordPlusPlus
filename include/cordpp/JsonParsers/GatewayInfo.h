#ifndef CORDPP_JSONPARSER_GATEWAY_H
#define CORDPP_JSONPARSER_GATEWAY_H

#include <glaze/glaze.hpp>
#include <cordpp/Entities/GatewayInfo.h>

template<>
struct glz::meta<cordpp::GatewayInfo>
{
    using T = cordpp::GatewayInfo;
    static constexpr auto value = glz::object(
        "url", &T::Url
    );
};

#endif