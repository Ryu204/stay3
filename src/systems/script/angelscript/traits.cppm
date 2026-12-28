module;

#include <cassert>
#include <angelscript.h>

export module stay3.system.script.angelscript:traits;

import :comp_object;

namespace st::as {

template<typename type>
struct traits {
};

template<>
struct traits<comp_object> {
    using self = comp_object;
    static self return_from_script(asIScriptContext &ctx) {
        auto *raw = ctx.GetAddressOfReturnValue();
        assert(raw != nullptr);
        auto *obj_ptr = *static_cast<asIScriptObject **>(raw);
        return {obj_ptr};
    }
};

} // namespace st::as