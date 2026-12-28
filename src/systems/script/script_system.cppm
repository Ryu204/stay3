module;

#include <cassert>

export module stay3.system.script;

import std;
import stay3.core;
import stay3.ecs;
import stay3.node;
import stay3.input;

export import :types;
export import :source_list;
export import :comp;
export import :comp_impl;
export import :comp_db;

namespace st {

export class script_system;

namespace script {

export class status {
    bool m_did_error_occur{false};
    friend class st::script_system;

public:
    [[nodiscard]] bool did_error_occur() const;
};

} // namespace script

struct state {
    as::engine engine;
    comp_db db;
};

struct sources {
    std::vector<script::source> src;
    std::vector<script::id> ids;
};

export class script_system {
    std::optional<state> m_state;
    std::optional<sources> m_sources;

    template<script::id id>
    void on_comp_constructed(ecs_registry &reg, entity en) {
        auto &&base_impl = on_comp_constructed(id, reg, en);
        if(base_impl.has_value()) {
            reg.emplace<script::comp_impl<id>>(en, std::move(base_impl.value()));
        }
    }
    std::optional<script::base_comp_impl> on_comp_constructed(script::id id, ecs_registry &reg, entity en);

    template<script::id id>
    void on_comp_destroyed(ecs_registry &reg, entity en) {
        reg.destroy_if_exist<script::comp_impl<id>>(en);
    }
    template<script::id id>
    void on_comp_impl_destroyed(ecs_registry &reg, entity en) {
        auto proxy = reg.get<mut<script::comp_impl<id>>>(en);
        on_comp_impl_destroyed(*proxy, reg, en);
    }
    void on_comp_impl_destroyed(script::base_comp_impl &impl, ecs_registry &reg, entity en);

    void (script_system::*setup_signals)(ecs_registry &reg);
    template<script::id... ids>
    void setup_signals_impl(ecs_registry &reg) {
        const auto fn = [&reg, this]<script::id id>() {
            reg.on<comp_event::construct, script::comp<id>>().template connect<&script_system::on_comp_constructed<id>>(*this);
            reg.on<comp_event::destroy, script::comp<id>>().template connect<&script_system::on_comp_destroyed<id>>(*this);
            reg.on<comp_event::destroy, script::comp_impl<id>>().template connect<&script_system::on_comp_impl_destroyed<id>>(*this);
        };
        (fn.template operator()<ids>(), ...);
    }

    [[nodiscard]] std::expected<void, std::monostate> load_scripts(tree_context &);

    static void remove_vars(any_map &vars);
    static script::status &add_vars(any_map &vars);

public:
    template<script::id... ids>
    script_system(script::source_list<ids...> src)
        : m_sources{
              {
                  std::move(src).consume_content(),
                  {ids...},
              },
          },
          setup_signals{&script_system::setup_signals_impl<ids...>} {
        static_assert(std::is_move_constructible_v<decltype(src)>);
    }

    void start(tree_context &ctx);
    void cleanup(tree_context &ctx);
    void update(seconds, tree_context &);
    void post_update(seconds, tree_context &);
    void input(const event &, tree_context &);
};

} // namespace st