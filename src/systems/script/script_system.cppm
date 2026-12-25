export module stay3.system.script;

import std;
import stay3.node;
import stay3.system.script.angelscript;

namespace st {

export class script_system_populate_vars {
public:
    static void start(tree_context &ctx);
};

export class script_system {
    std::optional<as::engine> engine;

public:
    void start(tree_context &ctx);
};
} // namespace st