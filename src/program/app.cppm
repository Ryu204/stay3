module;

export module stay3.program:app;

import std;

import stay3.ecs;
import stay3.node;
import stay3.graphics.core;
import stay3.core;
import stay3.physics;
import stay3.system.render;
import stay3.system.script;
import :config;

export namespace st {
class app {
public:
    app(const app_config &config = {});
    system_manager<tree_context> &systems();
    void run();

    template<script::id... ids>
    app &add_script_system(script::source_list<ids...> sources) {
        m_ecs_systems
            .add<script_system<ids...>>(std::move(sources))
            .template run_as<sys_type::start>(sys_priority::very_low)
            .template run_as<sys_type::update>(sys_priority::very_low)
            .template run_as<sys_type::cleanup>(sys_priority::very_high);

        return *this;
    }

private:
    enum class window_closed : std::uint8_t {
        yes,
        no,
    };
    enum class should_exit : std::uint8_t {
        yes,
        no
    };

    app &enable_default_systems();
    void add_runtime_info();
    should_exit update(seconds delta);
    void on_frame();
    window_closed input();
    void render();
    void close_window();

    stop_watch m_watch;
    seconds m_pending_time{0.F};
    seconds m_time_per_update;

    glfw_window m_window;

    system_manager<tree_context> m_ecs_systems;
    tree_context m_tree_context;
    app_config m_config;
};
} // namespace st
