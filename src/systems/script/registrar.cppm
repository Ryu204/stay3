module;

#include <cassert>

export module stay3.system.script:registrar;

import std;
import stay3.core;
import stay3.system.script.angelscript;
import :types;
import :source_list;

namespace st {

export class registrar {
    std::unordered_map<script::id, as::script_source> m_script_sources;
    std::vector<script::id> m_ordered_script_sources;
    id_generator<std::uint32_t> placeholder_idgen;

    [[nodiscard]] std::string get_placeholder_module_name() {
        return std::format("module_{}", placeholder_idgen.create());
    }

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

    template<script::id id>
    void register_script(script::source_memory src) {
        assert(!m_script_sources.contains(id) && "Duplicated id");

        std::string &&module_effective_name =
            src.module_name
                ? std::move(src.module_name.value())
                : get_placeholder_module_name();
        m_script_sources.try_emplace(
            id,
            std::in_place_type<as::script_source_memory>,
            std::move(src.content),
            module_effective_name);
        m_ordered_script_sources.push_back(id);
    }

    template<script::id id>
    void register_script(script::source_file src) {
        assert(!m_script_sources.contains(id) && "Duplicated id");

        std::string &&module_effective_name =
            src.module_name
                ? std::move(src.module_name.value())
                : src.filepath.filename().string();
        m_script_sources.try_emplace(
            id, std::in_place_type<as::script_source_file>,
            std::move(src.filepath), module_effective_name);
        m_ordered_script_sources.push_back(id);
    }
};

} // namespace st