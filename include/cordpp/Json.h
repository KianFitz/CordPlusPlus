#ifndef CORDPP_JSON_H
#define CORDPP_JSON_H

#include <expected>
#include <string_view>
#include <string>
#include <glaze/glaze.hpp>

namespace cordpp
{
    template <typename T>
    [[nodiscard]] std::expected<T, std::string> parse(std::string_view json)
    {
        constexpr glz::opts opts{ .error_on_unknown_keys = false };
        T value{};
        if (const glz::error_ctx ec = glz::read<opts>(value, json))
            return std::unexpected(glz::format_error(ec, json));
        return value;
    }

    template <typename T>
    [[nodiscard]] std::string serialize(const T& value)
    {
        return glz::write_json(value).value_or("ERROR: Unable to serialise JSON value.");
    }
}
#endif