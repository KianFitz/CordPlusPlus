#ifndef CORDPP_PARSERS_SNOWFLAKE_H
#define CORDPP_PARSERS_SNOWFLAKE_H

#include <glaze/glaze.hpp>
#include <cordpp/Entities/Snowflake.h>

namespace glz
{
    template <>
    struct to<JSON, cordpp::Snowflake>
    {
        template <auto Opts>
        static void op(auto&& value, is_context auto&& ctx, auto&&... args)
        {
            to<JSON, std::string>::template op<Opts>(value.to_string(), ctx, args...);
        }
    };

    template <>
    struct from<JSON, cordpp::Snowflake>
    {
        template <auto Opts>
        static void op(auto&& value, is_context auto&& ctx, auto&&... args)
        {
            std::string s;
            from<JSON, std::string>::template op<Opts>(s, ctx, args...);
            if (auto sf = cordpp::Snowflake::from_string(s))
                value = *sf;
            else
                ctx.error = glz::error_code::parse_number_failure;
        }
    };
}

#endif