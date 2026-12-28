module;

#include <cassert>

module stay3.system.script:registrar;

import std;
import stay3.core;
import stay3.system.script.angelscript;
import :types;
import :source_list;

namespace st {

struct load_script_result {
    std::expected<as::component_type_info, script_error> res;
    std::string module_name;
};

class registrar {
    std::vector<as::script_source> m_script_sources;
    id_generator<std::uint32_t> placeholder_idgen;

    [[nodiscard]] std::string get_placeholder_module_name() {
        return std::format("module_{}", placeholder_idgen.create());
    }

    void cleanup() {
        m_script_sources.clear();
    }

public:
    using load_all_result = std::vector<load_script_result>;
    [[nodiscard]] load_all_result load_all_scripts(as::engine &engine) {
        load_all_result result;
        for(auto &&source: m_script_sources) {
            std::string module_name = std::visit([](auto &src) { return src.module_name; }, source);
            result.emplace_back(
                engine.load_script(std::move(source)),
                std::move(module_name));
        }
        cleanup();
        return result;
    }

    void register_script(script::source_memory src) {
        std::string &&module_effective_name =
            src.module_name
                ? std::move(src.module_name.value())
                : get_placeholder_module_name();
        m_script_sources.emplace_back(
            std::in_place_type<as::script_source_memory>,
            std::move(src.content),
std::move(            module_effective_name));
    }

    void register_script(script::source_file src) {
        std::string &&module_effective_name =
            src.module_name
                ? std::move(src.module_name.value())
                : src.filepath.filename().string();
        m_script_sources.emplace_back(
            std::in_place_type<as::script_source_file>,
            std::move(src.filepath), 
            std::move(module_effective_name));
    }
};

} // namespace st