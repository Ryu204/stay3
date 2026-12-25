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

template<typename strong>
concept is_strong_typedef_like = requires {
    typename std::remove_cvref_t<strong>::tag_t;
    typename std::remove_cvref_t<strong>::raw_t;
    std::remove_cvref_t<strong>::traits_v;
};

template<typename strong>
concept equal_strong_typedef = std::is_same_v<std::remove_cvref_t<strong>, strong_typedef<typename std::remove_cvref_t<strong>::tag_t, typename std::remove_cvref_t<strong>::raw_t, std::remove_cvref_t<strong>::traits_v>>;

export template<typename strong>
concept is_strong_typedef = requires {
    requires is_strong_typedef_like<strong>;
    requires equal_strong_typedef<strong>;
};

} // namespace st

export template<typename tag, typename raw, st::strong_typedef_trait traits>
    requires((traits & st::strong_typedef_trait::hash) == st::strong_typedef_trait::hash)
struct std::hash<st::strong_typedef<tag, raw, traits>> {
    std::size_t operator()(const st::strong_typedef<tag, raw, traits> &val) const {
        return std::hash<raw>{}(val.raw);
    }
};