module;

#include <cassert>

module stay3.system.script:registrar_impl;

import std;
import stay3.core;
import stay3.system.script.angelscript;
import :types;

namespace st {

class registrar_impl {
    std::unordered_map<script::id, as::script_source> m_script_sources;
    std::vector<script::id> m_ordered_script_sources;
    id_generator<script::id::raw_t> idgen;

    void cleanup() {
        m_script_sources.clear();
        m_ordered_script_sources.clear();
    }

public:
    using errors = std::vector<script_error>;
    [[nodiscard]] std::optional<errors> load_all_scripts(as::engine &engine) {
        std::optional<errors> res;
        for(const auto id: m_ordered_script_sources) {
            auto iter = m_script_sources.find(id);
            assert(iter != m_script_sources.end());
            as::script_source source{std::move(iter->second)};
            m_script_sources.erase(iter);

            if(auto load_res = engine.load_script(std::move(source)); !load_res.has_value()) {
                if(!res) {
                    res = errors{};
                }
                res->emplace_back(std::move(load_res).error().message);
            }
        }
        cleanup();
        return res;
    }

    script::id register_script_from_memory(as::script_source_memory source) {
        const script::id id{idgen.create()};
        assert(!m_script_sources.contains(id) && "Duplicated id");

        m_script_sources.try_emplace(
            id,
            std::in_place_type<as::script_source_memory>,
            std::move(source));
        m_ordered_script_sources.push_back(id);
        return id;
    }

    script::id register_script_from_file(std::filesystem::path filepath, std::optional<std::string> module_name = std::nullopt) {
        const script::id id{idgen.create()};
        assert(!m_script_sources.contains(id) && "Duplicated id");
        std::string module_effective_name = module_name == std::nullopt
                                                ? filepath.string()
                                                : std::move(module_name.value());
        m_script_sources.try_emplace(
            id, std::in_place_type<as::script_source_file>,
            std::move(filepath), module_effective_name);
        m_ordered_script_sources.push_back(id);
        return id;
    }
};
} // namespace st