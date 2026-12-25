module;

#include <cassert>
#include <angelscript.h>
module stay3.system.script_legacy.angelscript:register_transform;

import stay3.core;
import :engine;
import :register_type;

namespace st::ags {

void register_transform(ags_engine &engine) {
    const auto *class_name = "Transform";
    auto res = engine->RegisterObjectType(class_name, sizeof(transform), asOBJ_REF);
}

} // namespace st::ags