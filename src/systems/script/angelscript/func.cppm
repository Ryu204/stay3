module;

#include <cassert>
#include <angelscript.h>

export module stay3.system.script.angelscript:func;

import std;

namespace st::as {

export class func {
private:
    std::reference_wrapper<asIScriptFunction> impl;

public:
    [[nodiscard]] const asIScriptFunction *get() const {
        return &impl.get();
    }

    [[nodiscard]] asIScriptFunction *get() {
        return const_cast<asIScriptFunction *>(const_cast<const func *>(this)->get());
    }

    func(asIScriptFunction &func): impl{func} {}
};

export template<typename type>
concept script_func = std::derived_from<type, func> && requires {
    typename type::return_t;
};

} // namespace st::as