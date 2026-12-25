module;

#include <cassert>

module stay3.system.script_legacy.angelscript:register_all;

import stay3.ecs;
import :engine;
import :register_entity;
import :register_logger;
import :register_tree_context;
import :register_primitives;
import :register_vector;
import :register_transform;
import :register_assertion;

namespace st::ags {
void register_all_types(ags_engine &engine, bool register_assert) {
    register_entity(engine);
    register_logger(engine);
    register_tree_context(engine);
    if(register_assert) {
        register_assertion(engine);
    }
    register_all_vectors(engine);
    // register_transform(engine);
}
} // namespace st::ags