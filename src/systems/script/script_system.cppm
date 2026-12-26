export module stay3.system.script;

import std;
import stay3.node;
import stay3.core;
import stay3.system.script.angelscript;

export import :registrar;
export import :types;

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

export class script_system_populate_vars {
public:
    static void start(tree_context &ctx);
};

export class script_system {
    std::optional<as::engine> m_engine;

    static script::status &populate_vars(any_map &vars);
    [[nodiscard]] std::expected<void, std::monostate> load_scripts(tree_context &ctx);

public:
    void start(tree_context &ctx);
};
} // namespace st