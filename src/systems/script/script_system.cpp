module stay3.system.script;

import std;
import stay3.system.script.angelscript;
import :components_registrar;

namespace st {

void script_system_populate_vars::start(tree_context &ctx) {
    auto &vars = ctx.vars();
    vars.emplace<components_registrar>();
}

void script_system::start(tree_context &ctx) {
    auto &vars = ctx.vars();
    auto &registrar = vars.get<components_registrar>();

    std::unique_ptr<
        any_map, decltype([](any_map *val) {
            val->erase<components_registrar>();
        })>
        remove_registrar_at_exit{&vars};

    engine = std::make_optional<as::engine>();
    if(auto load_result = registrar.load_all_scripts(*engine)) {
        log::warn("Failed to load scripts:\n");
        for(const auto &msg: load_result.value()) {
            log::warn(msg.message, "\n");
        }
    }
}

} // namespace st