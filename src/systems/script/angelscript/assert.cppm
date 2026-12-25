module;

#include <cassert>

module stay3.system.script.angelscript:assert;

import std;
import stay3.core;

namespace st::as {

[[nodiscard]] bool check(int angelscript_result) {
    return angelscript_result >= 0;
}

void require_valid(int angelscript_result) {
    assert(check(angelscript_result));
}

void require_valid(int angelscript_result, const char *msg) {
    assert(check(angelscript_result) && msg);
}

template<typename func>
    requires std::is_same_v<std::invoke_result_t<func>, std::string>
void require_valid(int angelscript_result, func msg_func) {
    if(!check(angelscript_result)) {
        log::error(msg_func.operator()());
        std::abort();
    }
}

} // namespace st::as
