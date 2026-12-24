export module stay3.core:strong_typedef;

import std;

namespace st {

using underlying_trait = std::uint8_t;

enum class strong_typedef_trait : underlying_trait {
    none = 0,
    order = 1 << 0,
    eq = 1 << 1,
};

consteval strong_typedef_trait operator|(strong_typedef_trait left, strong_typedef_trait right) {
    return static_cast<strong_typedef_trait>(
        static_cast<underlying_trait>(left) | static_cast<underlying_trait>(right));
}

consteval strong_typedef_trait operator&(strong_typedef_trait left, strong_typedef_trait right) {
    return static_cast<strong_typedef_trait>(
        static_cast<underlying_trait>(left) & static_cast<underlying_trait>(right));
}

export template<
    typename tag,
    typename raw_type = std::int32_t,
    strong_typedef_trait traits = strong_typedef_trait::none>
class strong_typedef {
    raw_type raw{static_cast<raw_type>(0)};

public:
    constexpr explicit strong_typedef(raw_type value): raw{value} {}

    using with_order = strong_typedef<tag, raw_type, traits | strong_typedef_trait::order>;
    using with_eq = strong_typedef<tag, raw_type, traits | strong_typedef_trait::eq>;
    using underlying_t = raw_type;

    template<typename self>
    [[nodiscard]] bool operator==(this const self &sself, const self &other)
        requires((traits & strong_typedef_trait::eq) == strong_typedef_trait::eq)
    {
        return sself.raw == other.raw;
    }

    template<typename self>
    [[nodiscard]] bool operator!=(this const self &sself, const self &other)
        requires((traits & strong_typedef_trait::eq) == strong_typedef_trait::eq)
    {
        return sself.raw != other.raw;
    }

    template<typename self>
    [[nodiscard]] bool operator<(this const self &sself, const self &other)
        requires((traits & strong_typedef_trait::order) == strong_typedef_trait::order)
    {
        return sself.raw < other.raw;
    }

    template<typename self>
    [[nodiscard]] bool operator>(this const self &sself, const self &other)
        requires((traits & strong_typedef_trait::order) == strong_typedef_trait::order)
    {
        return sself.raw > other.raw;
    }

    template<typename self>
    [[nodiscard]] bool operator<=(this const self &sself, const self &other)
        requires((traits & strong_typedef_trait::order) == strong_typedef_trait::order)
    {
        return sself.raw <= other.raw;
    }

    template<typename self>
    [[nodiscard]] bool operator>=(this const self &sself, const self &other)
        requires((traits & strong_typedef_trait::order) == strong_typedef_trait::order)
    {
        return sself.raw >= other.raw;
    }
};

} // namespace st