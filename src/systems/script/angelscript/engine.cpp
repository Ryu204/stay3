module;

#include <cassert>
#include <expected>
#include <angelscript.h>
#include <scriptbuilder/scriptbuilder.h>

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
}

void engine::on_error_handler(const asSMessageInfo *msg) {
    log::write(
        convert(msg->type),
        std::format(
            "Error at {}:{}:{}: {}",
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

    const std::string module_name{
        std::move(source).visit(
            [](auto &&source) {
                return std::forward<decltype(source)>(source).module_name;
            }),
    };
    if(!check(builder.StartNewModule(ptr.get(), module_name.c_str()))) {
        return ret_err("Failed to create new module.");
    }

    if(!std::move(source)
            .visit(
                [this](auto &&source) {
                    return load_section(std::forward<decltype(source)>(source));
                })) {
        return ret_err("Failed to load script content. Check the errors and try again.");
    }

    if(!check(builder.BuildModule())) {
        return ret_err("Failed to compile script. Check the errors and try again.");
    }

    return {};
}

bool engine::load_section(const script_source_file &source) {
    assert(ptr);
    auto &builder = addons->script_builder;
    return check(builder.AddSectionFromFile(source.filepath.filename().c_str()));
}

bool engine::load_section(const script_source_memory &source) {
    assert(ptr);
    auto &builder = addons->script_builder;
    return check(builder.AddSectionFromMemory("main_section", source.content.c_str()));
}

} // namespace st::as