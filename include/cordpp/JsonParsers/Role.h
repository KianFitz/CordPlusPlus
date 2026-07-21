#ifndef CORDPP_PARSERS_ROLE_H
#define CORDPP_PARSERS_ROLE_H

#include <glaze/glaze.hpp>
#include <cordpp/Entities/Role.h>
#include <cordpp/JsonParsers/Snowflake.h>
#include <charconv>
#include <string>


namespace glz
{
    template <>
    struct to<JSON, cordpp::Permissions>
    {
        template <auto Opts>
        static void op(auto&& value, is_context auto&& ctx, auto&&... args)
        {
            to<JSON, std::string>::template op<Opts>(std::to_string(static_cast<uint64>(value)), ctx, args...);
        }
    };

    template <>
    struct from<JSON, cordpp::Permissions>
    {
        template <auto Opts>
        static void op(auto&& value, is_context auto&& ctx, auto&&... args)
        {
            std::string s;
            from<JSON, std::string>::template op<Opts>(s, ctx, args...);

            if (bool(ctx.error))
                return;

            uint64 result;
            auto [ptr, err] = std::from_chars(s.data(), s.data() + s.size(), result);
            if (err != std::errc{} || ptr != s.data() + s.size())
            {
                ctx.error = glz::error_code::parse_number_failure;
            }
            else
                value = static_cast<cordpp::Permissions>(result);
        }
    };
}

template<>
struct glz::meta<cordpp::Role>
{
    using T = cordpp::Role;
    static constexpr auto value = glz::object(
        "id", &T::Id,
        "name", &T::Name,
        "color", &T::Color,
        "hoist", &T::Hoist,
        "permissions", &T::RolePermissions,
        "managed", &T::Managed,
        "mentionable", &T::Mentionable
    );
};

#endif