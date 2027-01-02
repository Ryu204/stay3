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
    const auto *module_name = maybe_module_name != nullptr ? maybe_module_name : "<module>";
    const auto *section_name = section != nullptr ? section : "<section>";
    const auto *func_name = func->GetDeclaration();
    const auto *desc = ctx->GetExceptionString();

    text << module_name << ':' << section_name << ':' << line
         << ':' << func_name << ":\n"
         << "Throws \"" << desc << '"';

    if(show_stack) {
        text << "\n--- begin call stack ---";
        for(asUINT i = 1; i < ctx->GetCallstackSize(); i++) {
            func = ctx->GetFunction(i);
            text << '\n';
            if(func != nullptr) {
                if(func->GetFuncType() == asFUNC_SCRIPT) {
                    line = ctx->GetLineNumber(i, nullptr, &section);
                    text << (section != nullptr ? section : "<section>") << ':' << line << ':' << func->GetDeclaration();
                } else {
                    // The context is being reused by the application for a nested call
                    text << "{...application...}: " << func->GetDeclaration();
                }
            } else {
                // The context is being reused by the script engine for a nested call
                text << "{...script engine...}";
            }
        }
        text << "\n--- end call stack ----";
    }

    return text.str();
}

} // namespace st::as
