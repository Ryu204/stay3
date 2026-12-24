#include <catch2/catch_test_macros.hpp>

import std;
import stay3.core;

template<typename t>
concept bool_testable = std::convertible_to<t, bool>;
template<typename type_t, typename type_u>
concept partially_ordered_with = requires(const std::remove_reference_t<type_t> &t,
                                          const std::remove_reference_t<type_u> &u) {
    { t < u } -> bool_testable;
    { t > u } -> bool_testable;
    { t <= u } -> bool_testable;
    { t >= u } -> bool_testable;
    { u < t } -> bool_testable;
    { u > t } -> bool_testable;
    { u <= t } -> bool_testable;
    { u >= t } -> bool_testable;
};

template<typename type>
concept partially_ordered = partially_ordered_with<type, type>;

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
    using day_t = day::underlying_t;
    using month_t = month::underlying_t;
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
    using strong = st::strong_typedef<struct tag>;
    SECTION("underlying type") {
        STATIC_REQUIRE(std::is_same_v<std::int32_t, strong::underlying_t>);
        struct empty {};
        using strong_custom = st::strong_typedef<struct tag, empty>;
        STATIC_REQUIRE(std::is_same_v<empty, strong_custom::underlying_t>);
    }
}