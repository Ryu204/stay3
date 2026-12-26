module;

#include <cassert>

export module stay3.system.script:main;

import std;
import stay3.node;
import stay3.core;
import stay3.input;
import stay3.ecs;
import stay3.system.script.angelscript;

export import :types;
export import :registrar;

namespace st {

export template<script::id... ids>
class script_system;

namespace script {

export class status {
    bool m_did_error_occur{false};
    template<id... ids>
    friend class st::script_system;

public:
    [[nodiscard]] bool did_error_occur() const {
        return m_did_error_occur;
    }
};

} // namespace script

export template<script::id... ids>
class script_system {
    script::source_list<ids...> m_sources;
    std::optional<as::engine> m_engine;

    static script::status &add_vars(any_map &vars) {
        return vars.emplace<script::status>();
    }

    static void remove_vars(any_map &vars) {
        vars.erase<script::status>();
    }

    void setup_signals(ecs_registry &) {
    }

    [[nodiscard]] std::expected<void, std::monostate> load_scripts(tree_context &) {
        m_engine = std::make_optional<as::engine>();

        registrar rgt;
        auto &&sources = std::move(m_sources).consume_content();
        auto register_script = [&rgt]<script::id sid>(script::source src) {
            std::visit(
                [&rgt](auto &&src) {
                    rgt.register_script<sid>(std::forward<decltype(src)>(src));
                },
                std::move(src));
        };
        assert(sizeof...(ids) == sources.size());
        auto source_i = 0u;
        (register_script.template operator()<ids>(std::move(sources[source_i++])), ...);

        if(auto load_result = rgt.load_all_scripts(*m_engine)) {
            log::warn("There are ", load_result->size(), " error(s) when loading scripts during system start");
            for(auto i = 0u; i < load_result->size(); ++i) {
                const auto &msg = load_result->at(i);
                log::warn("Error ", i, ": ", msg.message);
            }
            return std::unexpected{std::monostate{}};
        }
        return {};
    }

public:
    static_assert(std::is_move_constructible_v<script::source_list<ids...>>);
    script_system(script::source_list<ids...> sources)
        : m_sources{std::move(sources)} {
    }

    void start(tree_context &ctx) {
        auto &vars = ctx.vars();
        auto &status = add_vars(vars);
        if(!load_scripts(ctx).has_value()) {
            status.m_did_error_occur = true;
        }

        auto &reg = ctx.ecs();
        setup_signals(reg);
    }

    void cleanup(tree_context &ctx) {
        auto &vars = ctx.vars();
        remove_vars(vars);
        m_engine.reset();
    }

    void update(seconds, tree_context &) {
    }

    void post_update(seconds, tree_context &) {
    }

    void input(const event &, tree_context &) {
    }
};

} // namespace st