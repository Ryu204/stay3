module;

#include <cassert>
#include <angelscript.h>
#include <scriptbuilder/scriptbuilder.h>
#include <scriptstdstring/scriptstdstring.h>

module stay3.system.script.angelscript;

import std;
import stay3.core;
import :convert;
import :error_handling;
import :func;
import :type_info;

namespace st::as {

void engine_deleter::operator()(asIScriptEngine *ptr) {
    assert(ptr);
    require_valid(ptr->ShutDownAndRelease(), "Failed to destroy angelscript engine");
}

void context_deleter::operator()(asIScriptContext *ctx) {
    assert(ctx);
    require_valid(ctx->Release(), "Failed to destroy angelscript context");
}

void engine::initialize_engine() {
    assert(ptr);
    require_valid(
        ptr->SetMessageCallback(asFUNCTION(on_error_handler), nullptr, asCALL_CDECL),
        "Failed to set script global error handler");
    require_valid(ptr->SetTranslateAppExceptionCallback(
                      asFUNCTION(translate_exception), nullptr, asCALL_CDECL),
                  "Failed to set exception translation handler");
    register_primitive_types();
    register_builtin_functions();
    addons = std::make_unique<engine_addons>();
    ctx = decltype(ctx){ptr->CreateContext()};
}

void engine::register_primitive_types() {
    assert(ptr);
    RegisterStdString(ptr.get());
}

void engine::register_builtin_functions() {
    assert(ptr);
    require_valid(ptr->RegisterGlobalFunction(
                      "void print(const string &in)", asFUNCTION(log::info<const std::string &>), asCALL_CDECL),
                  "Failed to register \"print\"");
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

void engine::translate_exception(asIScriptContext *ctx) {
    try {
        throw;
    } catch(angelscript_error &e) {
        e.message = "Angelscript exception: " + e.message;
        ctx->SetException(e.what());
    } catch(error &e) {
        e.message = "Host exception: " + e.message;
        ctx->SetException(e.what());
    } catch(std::exception &e) {
        ctx->SetException(e.what());
    } catch(...) {
        ctx->SetException("Unknown exception");
    }
}

engine::engine()
    : ptr{asCreateScriptEngine()} {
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

    return build_type_info(module_name);
}

build_type_info_result engine::build_type_info(const std::string &module_name) {
    assert(ptr);
    const auto *built_module =
        ptr->GetModule(module_name.c_str(), asEGMFlags::asGM_ONLY_IF_EXISTS);
    auto &builder = addons->script_builder;
    assert(built_module && "module was not built");
    return component_type_info::build_type_info(builder, *built_module);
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