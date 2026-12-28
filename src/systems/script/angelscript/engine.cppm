module;

#include <cassert>
#include <angelscript.h>
#include <scriptbuilder/scriptbuilder.h>

export module stay3.system.script.angelscript:engine;

import std;
import :script_source;
import :error;
import :type_info;
import :func;
import :traits;

namespace st::as {

struct engine_deleter {
    static void operator()(asIScriptEngine *ptr);
};

struct context_deleter {
    static void operator()(asIScriptContext *ctx);
};

using build_type_info_result =
    std::expected<component_type_info, angelscript_error>;
using load_result = build_type_info_result;

struct engine_addons {
    CScriptBuilder script_builder;
};

std::string get_exception_str(asIScriptContext *ctx, bool show_stack);

export class engine {
    std::unique_ptr<asIScriptEngine, engine_deleter> ptr;
    std::unique_ptr<engine_addons> addons;
    std::unique_ptr<asIScriptContext, context_deleter> ctx;

    void initialize_engine();
    void register_primitive_types();
    void register_builtin_functions();
    static void on_error_handler(const asSMessageInfo *msg);
    static void translate_exception(asIScriptContext *ctx);
    [[nodiscard]] bool load_section(const script_source_file &source);
    [[nodiscard]] bool load_section(const script_source_memory &source);
    [[nodiscard]] build_type_info_result build_type_info(const std::string &module_name);

public:
    engine();
    template<script_func fn_type>
    [[nodiscard]] std::expected<typename fn_type::return_t, angelscript_error>
    execute_func(fn_type &fn) {
        auto *fn_impl = fn.get();
        assert(ptr && ctx && fn_impl);
        require_valid(ctx->Prepare(fn_impl), "Failed to prepare function execution");

        const auto result = ctx->Execute();
        if(result == asEXECUTION_FINISHED) {
            return traits<typename fn_type::return_t>::return_from_script(*ctx);
        }
        if(result == asEXECUTION_EXCEPTION) {
            return std::unexpected<angelscript_error>{
                std::format("Script exception:\n{}\n\nDetails:{}",
                            ctx->GetExceptionString(), get_exception_str(ctx.get(), true)),
            };
        }
        return std::unexpected<angelscript_error>{"Unknown error"};
    }

    [[nodiscard]] load_result load_script(script_source source);
};

} // namespace st::as