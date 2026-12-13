module;

#include <entt/entt.hpp>

module stay3.ecs;

import std;

namespace st {

entity::entity(entt::entity en)
    : m_raw{en} {}

entity::entity()
    : m_raw{entt::null} {}

entity::operator entt::entity() const {
    return m_raw;
}

bool entity::is_null() const {
    return m_raw == entt::null;
}

std::uint32_t entity::numeric() const {
    assert(!is_null() && "Null entity access");
    return static_cast<std::uint32_t>(m_raw);
}

entity entity::from_numeric(std::uint32_t val) {
    static_assert(sizeof(entt::entity) == sizeof(std::uint32_t));
    static_assert(std::is_unsigned_v<std::underlying_type_t<entt::entity>>);
    return {static_cast<entt::entity>(val)};
}

std::size_t entity_hasher::operator()(const entity &en) const noexcept {
    return std::hash<entt::entity>::operator()(en.m_raw);
}

bool entity_equal::operator()(const entity &lhs, const entity &rhs) const noexcept {
    return lhs.m_raw == rhs.m_raw;
}

} // namespace st