#ifndef CORDPP_JSONFIELD_H
#define CORDPP_JSONFIELD_H

#include <optional>
#include <utility>

namespace cordpp
{
    template<typename T>
    class JsonField
    {
    public:
        constexpr JsonField() {}
        constexpr JsonField(std::nullptr_t) : m_value(std::make_optional(std::optional<T>{})) {}
        constexpr JsonField(T value) : m_value(std::make_optional(std::make_optional(std::move(value)))) {}

        constexpr JsonField& operator=(T value)
        {
            m_value = std::make_optional(std::make_optional(std::move(value)));
            return *this;
        }

        constexpr JsonField& operator=(std::nullptr_t)
        {
            m_value = std::make_optional(std::optional<T>{});
            return *this;
        }

        void reset() noexcept 
        {
            m_value.reset();
        }

        constexpr bool is_absent() const noexcept { return !m_value.has_value(); }
        constexpr bool is_null()   const noexcept { return m_value.has_value() && !m_value.value().has_value(); }
        constexpr bool has_value() const noexcept { return m_value.has_value() && m_value.value().has_value(); }
        constexpr const T& value() const { return m_value.value().value(); }

    private:
        std::optional<std::optional<T>> m_value;
    };
}

#endif