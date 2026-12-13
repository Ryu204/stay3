module;

#include <cassert>

#include <entt/fwd.hpp>

export module stay3.ecs:entity;

import std;

export namespace st {

class entity;

class entity;

static_assert(std::is_enum_v<entt::entity>, "st::entity is assumed to be composed of integers (in Angelscript binding)");

struct entity_hasher: std::hash<entt::entity> {
    std::size_t operator()(const entity &en) const noexcept;
};

struct entity_equal {
    bool operator()(const entity &lhs, const entity &rhs) const noexcept;
};

/**
 * @brief Transparent entity type, should not be inspected
 */
class entity {
public:
    entity(entt::entity en);
    entity();
    operator entt::entity() const;
    [[nodiscard]] bool is_null() const;
    [[nodiscard]] std::uint32_t numeric() const;
    static entity from_numeric(std::uint32_t val);

private:
    friend class entity_hasher;
    friend class entity_equal;
    entt::entity m_raw;
};

} // namespace st
