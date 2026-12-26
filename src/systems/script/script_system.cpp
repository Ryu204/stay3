module;
#include <cassert>
module stay3.system.script;

import std;
import stay3.system.script.angelscript;
import :registrar_impl;

namespace st {

namespace script {
bool status::did_error_occur() const {
    return m_did_error_occur;
}
} // namespace script

void script_system_populate_vars::start(tree_context &ctx) {
    auto &vars = ctx.vars();
    auto &impl = vars.emplace<registrar_impl>();
    vars.emplace<script::registrar>(impl);
}

void script_system::start(tree_context &ctx) {
    auto &vars = ctx.vars();
    auto &status = populate_vars(vars);
    if(!load_scripts(ctx).has_value()) {
        status.m_did_error_occur = true;
    }
}

script::status &script_system::populate_vars(any_map &vars) {
    return vars.emplace<script::status>();
}

std::expected<void, std::monostate> script_system::load_scripts(tree_context &ctx) {
    auto &vars = ctx.vars();
    auto &registrar = vars.get<registrar_impl>();

    std::unique_ptr<
        any_map, decltype([](any_map *val) {
            val->erase<script::registrar>();
            val->erase<registrar_impl>();
        })>
        remove_registrar_at_exit{&vars};

    m_engine = std::make_optional<as::engine>();
    if(auto load_result = registrar.load_all_scripts(*m_engine)) {
        log::warn("There are ", load_result->size(), " error(s) when loading scripts during system start");
        for(auto i = 0u; i < load_result->size(); ++i) {
            const auto &msg = load_result->at(i);
            log::warn("Error ", i, ": ", msg.message);
        }
        return std::unexpected{std::monostate{}};
    }
    return {};
}

} // namespace st