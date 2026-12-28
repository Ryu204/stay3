module;

#include <cassert>

export module stay3.system.script:comp_db;

import std;
import stay3.system.script.angelscript;
import :comp_impl;
import :types;

namespace st {

class comp_db {
    static_assert(std::is_move_constructible_v<as::component_type_info>);

    std::vector<as::component_type_info> m_types;
    std::unordered_map<script::id, std::size_t> m_id_map;

public:
    void add_component(script::id id, as::component_type_info type_info) {
        assert(!m_id_map.contains(id) && "Script id already registered");
        m_types.emplace_back(std::move(type_info));
        m_id_map.emplace(id, m_types.size() - 1);
    }

    [[nodiscard]] std::expected<script::base_comp_impl, script_error> instantiate(script::id id, as::engine &engine) {
        assert(m_id_map.contains(id) && "Script id not registered");
        auto &factory = m_types[m_id_map[id]].get_factory();
        auto instantiate_result = engine.execute_func(factory);
        if (!instantiate_result) {
            return std::unexpected<script_error>{std::move(instantiate_result.error().message)};
        }
        return std::move(instantiate_result.value());
    }
};

} // namespace st