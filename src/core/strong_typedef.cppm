module;
#include <type_traits>
export module stay3.core:strong_typedef;

import std;

namespace st {

using underlying_trait = std::uint8_t;

enum class strong_typedef_trait : underlying_trait {
    none = 0,
    order = 1 << 0,
    eq = 1 << 1,
    hash = 1 << 2,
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

    template<typename self>
    [[nodiscard]] std::size_t hash_self(this const self &sself)
        requires((traits & strong_typedef_trait::hash) == strong_typedef_trait::hash)
    {
        return std::hash<raw_type>{}(sself.raw);
    }

    friend std::conditional_t<
        (traits & strong_typedef_trait::hash) == strong_typedef_trait::hash,
        std::hash<strong_typedef<tag, raw_type, traits>>, void>;

public:
    constexpr explicit strong_typedef(raw_type value): raw{value} {}

    using with_order = strong_typedef<tag, raw_type, traits | strong_typedef_trait::order>;
    using with_eq = strong_typedef<tag, raw_type, traits | strong_typedef_trait::eq>;
    using with_hash = strong_typedef<tag, raw_type, traits | strong_typedef_trait::hash>;
    using tag_t = tag;
    using raw_t = raw_type;
    constexpr static auto traits_v = traits;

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

export template<typename strong>
concept strong_type =
    std::is_same_v<
        std::remove_cvref_t<strong>,
        strong_typedef<
            typename std::remove_cvref_t<strong>::tag_t,
            typename std::remove_cvref_t<strong>::raw_t,
            std::remove_cvref_t<strong>::traits_v>>
    && !std::is_assignable_v<strong, typename std::remove_cvref_t<strong>::raw_t>
    && !std::is_convertible_v<strong, typename std::remove_cvref_t<strong>::raw_t>;
} // namespace st

export template<st::strong_type strong>
    requires((std::remove_cvref_t<strong>::traits_v & st::strong_typedef_trait::hash) == st::strong_typedef_trait::hash)
struct std::hash<strong> {
    std::size_t operator()(const strong &val) const {
        return std::hash<typename std::remove_cvref_t<strong>::raw_t>{}(val.raw);
    }
};