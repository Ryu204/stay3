module;

#include <cassert>
#include <angelscript.h>
#include <scriptbuilder/scriptbuilder.h>

export module stay3.system.script.angelscript:engine;

import std;
import :script_source;
import :error;

namespace st::as {

struct engine_deleter {
    static void operator()(asIScriptEngine *ptr);
};

using load_result = std::expected<void, angelscript_error>;

struct engine_addons {
    CScriptBuilder script_builder;
};

export class engine {
    std::unique_ptr<asIScriptEngine, engine_deleter> ptr;
    std::unique_ptr<engine_addons> addons;

    void initialize_engine();
    void register_primitive_types();
    static void on_error_handler(const asSMessageInfo *msg);
    [[nodiscard]] bool load_section(const script_source_file &source);
    [[nodiscard]] bool load_section(const script_source_memory &source);

public:
    engine();

    [[nodiscard]] load_result load_script(script_source source);
};

} // namespace st::as