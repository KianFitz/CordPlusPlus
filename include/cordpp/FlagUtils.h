#ifndef CORDPP_FLAGUTILS_H
#define CORDPP_FLAGUTILS_H

#include <type_traits>

namespace cordpp
{
    template <typename E>
    struct FlagsEnableBitmaskOperators {
        static constexpr bool enable_bitmask = false;
    };

    template <typename E>
    concept Bitmask = FlagsEnableBitmaskOperators<E>::enable_bitmask;

    template <Bitmask E>
    constexpr E operator|(E Lhs, E Rhs) noexcept
    {
        return static_cast<E>(static_cast<std::underlying_type_t<E>>(Lhs) |
            static_cast<std::underlying_type_t<E>>(Rhs));
    }

    template <Bitmask E>
    constexpr E operator&(E Lhs, E Rhs) noexcept
    {
        return static_cast<E>(static_cast<std::underlying_type_t<E>>(Lhs) &
            static_cast<std::underlying_type_t<E>>(Rhs));
    }

    template <Bitmask E>
    constexpr E operator~(E value) noexcept
    {
        return static_cast<E>(~static_cast<std::underlying_type_t<E>>(value));
    }

    template <Bitmask E>
    constexpr E operator^(E Lhs, E Rhs) noexcept
    {
        return static_cast<E>(static_cast<std::underlying_type_t<E>>(Lhs) ^
            static_cast<std::underlying_type_t<E>>(Rhs));
    }

    template <Bitmask E>
    constexpr E& operator|=(E& Lhs, E Rhs) noexcept { return (Lhs = Lhs | Rhs); }

    template <Bitmask E>
    constexpr E& operator&=(E& Lhs, E Rhs) noexcept { return (Lhs = Lhs & Rhs); }

    template <Bitmask E>
    constexpr E& operator^=(E& Lhs, E Rhs) noexcept { return (Lhs = Lhs ^ Rhs); }

    template <Bitmask E>
    constexpr bool has(E value, E bits) noexcept { return (value & bits) == bits; }
}

#endif
