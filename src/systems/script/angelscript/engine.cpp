module;

#include <cassert>
#include <expected>
#include <angelscript.h>
#include <scriptbuilder/scriptbuilder.h>
#include <scriptstdstring/scriptstdstring.h>

module stay3.system.script.angelscript;

import std;
import stay3.core;
import :assert;
import :convert;

namespace st::as {

void engine_deleter::operator()(asIScriptEngine *ptr) {
    assert(ptr);
    ptr->ShutDownAndRelease();
}

void engine::initialize_engine() {
    assert(ptr);
    require_valid(
        ptr->SetMessageCallback(asFUNCTION(on_error_handler), nullptr, asCALL_CDECL),
        "Failed to set script global error handler");
    register_primitive_types();
}

void engine::register_primitive_types() {
    assert(ptr);
    RegisterStdString(ptr.get());
}

void engine::on_error_handler(const asSMessageInfo *msg) {
    log::write(
        convert(msg->type),
        std::format(
            "Uncaught error {}:{}:{}: {}",
            msg->section,
            msg->row,
            msg->col,
            msg->message));
}

engine::engine()
    : ptr{asCreateScriptEngine()}, addons{std::make_unique<engine_addons>()} {
    assert(ptr && "Failed to create script engine");
    initialize_engine();
}

load_result engine::load_script(script_source source) {
    assert(ptr);
    using ret_err = std::unexpected<angelscript_error>;
    auto &builder = addons->script_builder;

    const std::string &module_name{
        std::visit([](const auto &source) { return source.module_name; }, source),
    };
    if(!check(builder.StartNewModule(ptr.get(), module_name.c_str()))) {
        return ret_err{
            std::format(
                "{}: Failed to create new module.",
                module_name),
        };
    }

    if(!std::visit([this](const auto &source) { return load_section(source); }, source)) {
        return ret_err{
            std::format(
                "{}: Failed to load script content. Check the errors and try again.",
                module_name),
        };
    }

    if(!check(builder.BuildModule())) {
        return ret_err{
            std::format(
                "{}: Failed to compile script. Check the errors and try again.",
                module_name),
        };
    }

    return {};
}

bool engine::load_section(const script_source_file &source) {
    assert(ptr);
    auto &builder = addons->script_builder;
    return check(builder.AddSectionFromFile(source.filepath.string().c_str()));
}

bool engine::load_section(const script_source_memory &source) {
    assert(ptr);
    auto &builder = addons->script_builder;
    return check(builder.AddSectionFromMemory("main_section", source.content.c_str()));
}

} // namespace st::as