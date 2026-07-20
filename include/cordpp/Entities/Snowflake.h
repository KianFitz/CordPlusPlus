#ifndef CORDPP_SNOWFLAKE_H
#define CORDPP_SNOWFLAKE_H

#include "../Common.h"
#include <chrono>
#include <optional>
#include <system_error>
#include <charconv>
#include <string_view>
#include <type_traits>


namespace cordpp
{
    class Snowflake {
    public:
        static std::optional<Snowflake> from_string(std::string_view input) 
        {
            uint64 result{};

            auto [ptr, err] = std::from_chars(input.data(), input.data() + input.size(), result);
            if (err != std::errc{} || ptr != input.data() + input.size())
            {
                return std::nullopt;
            }

            return Snowflake(result);
        }

        std::string to_string() const { return std::to_string(m_internalId); }

        constexpr std::chrono::sys_time<std::chrono::milliseconds> timestamp() const 
        {
            return std::chrono::sys_time<std::chrono::milliseconds>{ std::chrono::milliseconds{ (m_internalId >> snowflake_timestamp_offset) + discord_epoch}};
        }

        constexpr uint64 value() const { return m_internalId; }

        [[nodiscard]]
        explicit constexpr Snowflake(uint64 snowflake) :
            m_internalId(snowflake) {};

        [[nodiscard]]
        explicit constexpr Snowflake() : m_internalId(0) {};

        friend auto operator<=>(const Snowflake&, const Snowflake&) = default;

    private:
        uint64 m_internalId;

        static constexpr uint8 snowflake_timestamp_offset = 22;
        static constexpr uint64 discord_epoch = 1420070400000;
    };
}

template <>
struct std::hash<cordpp::Snowflake> 
{
    std::size_t operator()(const cordpp::Snowflake& s) const noexcept 
    {
        return std::hash<uint64>()(s.value());
    }
};

#endif
