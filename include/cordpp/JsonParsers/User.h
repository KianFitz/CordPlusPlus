#ifndef CORDPP_PARSERS_USER_H
#define CORDPP_PARSERS_USER_H

#include <glaze/glaze.hpp>
#include <cordpp/Entities/User.h>
#include <cordpp/JsonParsers/Snowflake.h>

template<>
struct glz::meta<cordpp::User>
{
    using T = cordpp::User;
    static constexpr auto value = glz::object(
        "id", &T::Id,
        "username", &T::Username,
        "discriminator", &T::Discriminator,
        "global_name", &T::DisplayName,
        "avatar", &T::Avatar,
        "bot", &T::IsBot
    );
};

#endif