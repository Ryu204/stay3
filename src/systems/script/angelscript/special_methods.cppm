module;

#include <cassert>
#include <angelscript.h>

export module stay3.system.script.angelscript:special_methods;

import std;
import :func;
import :error;
import :comp_object;

namespace st::as {

class factory_func: public func {
public:
    using func::func;
    using return_t = comp_object;
};
static_assert(script_func<factory_func>);

} // namespace st::as