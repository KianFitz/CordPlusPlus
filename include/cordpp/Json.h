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
        auto result = glz::read_json<T>(json);
        if (result)
            return std::move(result.value());

        return std::unexpected(glz::format_error(result.error(), json));
    }

    template <typename T>
    [[nodiscard]] std::string serialize(const T& value)
    {
        return glz::write_json(value).value_or("ERROR: Unable to serialise JSON value.");
    }
}
#endif