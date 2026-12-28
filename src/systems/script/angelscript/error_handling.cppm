module;

#include <cassert>
#include <angelscript.h>

module stay3.system.script.angelscript:error_handling;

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

std::string get_exception_str(asIScriptContext *ctx, bool show_stack) {
    assert(ctx->GetState() == asEXECUTION_EXCEPTION && "Context not in exception state");

    std::stringstream text;

    const auto *func = ctx->GetExceptionFunction();
    assert(func);
    const char *section = nullptr;
    int line = ctx->GetExceptionLineNumber(nullptr, &section);
    const auto *maybe_module_name = func->GetModuleName();
    text << "func: " << func->GetDeclaration() << "\n";
    text << "modl: " << (maybe_module_name != nullptr ? maybe_module_name : "N/A") << "\n";
    text << "sect: " << (section != nullptr ? section : "N/A") << "\n";
    text << "line: " << line << "\n";
    text << "desc: " << ctx->GetExceptionString() << "\n";

    if(show_stack) {
        text << "--- call stack ---\n";
        for(asUINT i = 1; i < ctx->GetCallstackSize(); i++) {
            func = ctx->GetFunction(i);
            if(func != nullptr) {
                if(func->GetFuncType() == asFUNC_SCRIPT) {
                    line = ctx->GetLineNumber(i, nullptr, &section);
                    text << (section != nullptr ? section : "N/A") << " (" << line << "): " << func->GetDeclaration() << "\n";
                } else {
                    // The context is being reused by the application for a nested call
                    text << "{...application...}: " << func->GetDeclaration() << "\n";
                }
            } else {
                // The context is being reused by the script engine for a nested call
                text << "{...script engine...}\n";
            }
        }
    }

    return text.str();
}

} // namespace st::as
