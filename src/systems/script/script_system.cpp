module;

#include <cassert>

module stay3.system.script;

import stay3.core;
import stay3.ecs;

import :registrar;
import :comp_impl;

namespace st {

namespace script {

bool status::did_error_occur() const {
    return m_did_error_occur;
}

} // namespace script

script::status &script_system::add_vars(any_map &vars) {
    return vars.emplace<script::status>();
}

void script_system::remove_vars(any_map &vars) {
    vars.erase<script::status>();
}

std::optional<script::base_comp_impl> script_system::on_comp_constructed(script::id id, ecs_registry &reg, entity en) {
    auto instantiate_result = m_state->db.instantiate(id, m_state->engine);
    if(instantiate_result.has_value()) {
        return std::move(instantiate_result.value());
    }
    write_log<log::level::error>(instantiate_result.error());
    return {};
}

void script_system::on_comp_impl_destroyed(script::base_comp_impl &impl, ecs_registry &reg, entity en) {
}

std::expected<void, std::monostate> script_system::load_scripts(tree_context &) {
    m_state = std::make_optional<state>();

    registrar rgt;

    for(auto &src: m_sources->src) {
        std::visit(
            [&rgt](auto &&src) {
                rgt.register_script(std::forward<decltype(src)>(src));
            },
            std::move(src));
    }

    auto load_result = rgt.load_all_scripts(m_state->engine);
    assert(load_result.size() == m_sources->ids.size());
    const auto error_count = std::ranges::count_if(load_result, [](const auto &val) -> bool { return !val.res; });
    if(error_count > 0) {
        write_log<log::level::warn>(std::format(
            "There are {} error(s) when loading scripts during system start.", error_count));
    } else {
        write_log<log::level::info>(std::format(
            "Successfully loaded {} script(s).", load_result.size()));
    }
    for(auto i = 0u; i < load_result.size(); ++i) {
        auto &&[script_result, module_name] = load_result[i];
        if(!script_result) {
            write_log<log::level::warn>(
                std::format("Module \"{}\": {}", module_name, script_result.error().message));
        } else {
            write_log<log::level::info>(std::format("Module \"{}\" OK.", module_name));
            m_state->db.add_component(m_sources->ids.at(i), std::move(script_result.value()));
        }
    }
    m_sources.reset();
    return {};
}

void script_system::start(tree_context &ctx) {
    auto &vars = ctx.vars();
    auto &status = add_vars(vars);
    if(!load_scripts(ctx).has_value()) {
        status.m_did_error_occur = true;
    }

    auto &reg = ctx.ecs();
    (this->*setup_signals)(reg);
}

void script_system::cleanup(tree_context &ctx) {
    auto &vars = ctx.vars();
    remove_vars(vars);
    m_state.reset();
}

void script_system::update(seconds, tree_context &ctx) {
    auto &vars = ctx.vars();
    auto &status = vars.get<script::status>();
    if(!m_error_buffer.empty()) {
        status.m_did_error_occur = true;
    }
    status.m_last_frame_errors.swap(m_error_buffer);
    m_error_buffer.clear();
}

void script_system::post_update(seconds, tree_context &) {
}

void script_system::input(const event &, tree_context &) {
}

} // namespace st