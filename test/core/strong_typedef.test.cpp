#include <catch2/catch_test_macros.hpp>

import std;
import stay3.core;

template<typename type_t, typename type_u>
concept partially_ordered_with = requires(const std::remove_reference_t<type_t> &at,
                                          const std::remove_reference_t<type_u> &au) {
    { at < au } -> std::convertible_to<bool>;
    { at > au } -> std::convertible_to<bool>;
    { at <= au } -> std::convertible_to<bool>;
    { at >= au } -> std::convertible_to<bool>;
    { au < at } -> std::convertible_to<bool>;
    { au > at } -> std::convertible_to<bool>;
    { au <= at } -> std::convertible_to<bool>;
    { au >= at } -> std::convertible_to<bool>;
};

template<typename type>
concept std_hashable = requires(const std::remove_cvref_t<type> &value) {
    { std::hash<std::remove_cvref_t<type>>{}(value) }
    -> std::same_as<std::size_t>;
};

template<typename type>
concept partially_ordered = partially_ordered_with<type, type>;

template<typename type>
concept nttp = requires(std::integral_constant<type, type{0}> &actual_type) {
    actual_type;
};

TEST_CASE("Separate traits") {
    SECTION("eq") {
        SECTION("defined") {
            using day = st::strong_typedef<struct day_tag>::with_eq;
            STATIC_REQUIRE(std::equality_comparable<day>);
        }
        SECTION("not defined") {
            using day = st::strong_typedef<struct day_tag>;
            STATIC_REQUIRE_FALSE(std::equality_comparable<day>);
        }
    }
    SECTION("order") {
        SECTION("defined") {
            using day = st::strong_typedef<struct day_tag>::with_order;
            STATIC_REQUIRE(partially_ordered<day>);
        }
        SECTION("not defined") {
            using day = st::strong_typedef<struct day_tag>;
            STATIC_REQUIRE_FALSE(partially_ordered<day>);
        }
    }
    SECTION("hash") {
        SECTION("defined") {
            using day = st::strong_typedef<struct day_tag>::with_hash;
            STATIC_REQUIRE(std_hashable<day>);
        }
        SECTION("not defined") {
            using day = st::strong_typedef<struct day_tag>;
            STATIC_REQUIRE_FALSE(std_hashable<day>);
        }
    }
}

TEST_CASE("Combined traits") {
    SECTION("eq and order") {
        using day = st::strong_typedef<struct day_tag>::with_order::with_eq;
        STATIC_REQUIRE(std::equality_comparable<day>);
        STATIC_REQUIRE(partially_ordered<day>);
    }
}

TEST_CASE("Strong type gurantees") {
    using day = st::strong_typedef<struct day_tag, std::int32_t>::with_order::with_eq;
    using month = st::strong_typedef<struct month_tag, double>::with_order::with_eq;
    using day_t = day::raw_t;
    using month_t = month::raw_t;
    static_assert(!std::is_same_v<day_t, month_t>, "Test setup is incorrect");

    SECTION("constructor") {
        STATIC_REQUIRE(std::is_constructible_v<day, day>);
        STATIC_REQUIRE(std::is_constructible_v<day, day_t>);
        STATIC_REQUIRE_FALSE(std::is_constructible_v<day, month>);
        STATIC_REQUIRE(std::is_constructible_v<day, month_t>);
    }

    SECTION("assignment") {
        STATIC_REQUIRE(std::is_assignable_v<day, day>);
        STATIC_REQUIRE_FALSE(std::is_assignable_v<day, day_t>);
        STATIC_REQUIRE_FALSE(std::is_assignable_v<day, month>);
        STATIC_REQUIRE_FALSE(std::is_assignable_v<day, month_t>);
    }

    SECTION("comparison") {
        STATIC_REQUIRE_FALSE(partially_ordered_with<day, day_t>);
        STATIC_REQUIRE_FALSE(partially_ordered_with<day, month>);
        STATIC_REQUIRE_FALSE(partially_ordered_with<day, month_t>);
    }
}

TEST_CASE("Others") {
    struct raw {};
    using strong = st::strong_typedef<struct tag, raw>;
    SECTION("raw type") {
        STATIC_REQUIRE(std::is_same_v<raw, strong::raw_t>);
        struct empty {};
        using strong_custom = st::strong_typedef<struct tag, empty>;
        STATIC_REQUIRE(std::is_same_v<empty, strong_custom::raw_t>);
    }
    SECTION("tag type") {
        STATIC_REQUIRE(std::is_same_v<tag, strong::tag_t>);
        using strong_custom = st::strong_typedef<struct tag_2>;
        STATIC_REQUIRE(std::is_same_v<tag_2, strong_custom::tag_t>);
    }
    SECTION("concepts") {
        STATIC_REQUIRE(st::strong_type<st::strong_typedef<struct a, char>>);
        STATIC_REQUIRE(st::strong_type<st::strong_typedef<struct a, unsigned long long> &>);
        STATIC_REQUIRE(st::strong_type<const st::strong_typedef<struct a> &>);
        STATIC_REQUIRE(st::strong_type<const st::strong_typedef<struct a, short> &&>);
        STATIC_REQUIRE_FALSE(st::strong_type<std::string_view>);
        struct b: st::strong_typedef<b> {};
        STATIC_REQUIRE_FALSE(st::strong_type<b>);
        struct c: st::strong_typedef<struct d> {};
        STATIC_REQUIRE_FALSE(st::strong_type<c>);
        struct e: protected st::strong_typedef<struct e> {};
        STATIC_REQUIRE_FALSE(st::strong_type<e>);
    }
    SECTION("Structural") {
        STATIC_REQUIRE(nttp<st::strong_typedef<struct tag>>);
        STATIC_REQUIRE(nttp<st::strong_typedef<strong::with_hash::with_eq>>);
    }
}