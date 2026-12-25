module;

#include <cassert>
#include <angelscript.h>
#include <scriptarray/scriptarray.h>
#include <scriptbuilder/scriptbuilder.h>
#include <scriptdictionary/scriptdictionary.h>
#include <scriptstdstring/scriptstdstring.h>

export module stay3.system.script_legacy.angelscript;
export import :assertion;

import std;

import stay3.system.script_legacy;
import stay3.ecs;
import stay3.core;
import :engine;
import :objects;
import :entity_scripts_runner;
import :register_all;
import :ops_check;
import :lifecycle_method;
import :script_info;

namespace st {

namespace {

const char *const builtin_base_component_section_name = "__builtin_base_component";
#ifdef __has_embed
#    if __has_embed("./base_component.as")
#        ifdef __clang__
#            pragma clang diagnostic push
#            pragma clang diagnostic ignored "-Wc23-extensions"
#        endif

// NOLINTNEXTLINE(*-avoid-c-arrays)
constexpr char builtin_base_component_src[]{
#        embed "./base_component.as"
};

#        ifdef __clang__
#            pragma clang diagnostic pop
#        endif
#    else
#        error "Failed to embed ./base_component.as"
#    endif
#else
#    error "Compiler does not support #embed"
#endif

static_assert(sizeof(builtin_base_component_src) > 1, "Empty shader source");

} // namespace

export using ags_script_manager = script_manager<script_lang::angelscript>;
export using ags_scripts = scripts<script_lang::angelscript>;
export struct angelscript_system_config {
    bool strip_assertion{false};
};

struct system_state {
    ags_engine engine;
    CScriptBuilder scripts_builder;
    std::optional<int> base_component_typeid{std::nullopt};
    // So it turns out, `GetMethodByName` with `virtual = false` will return the method if it
    // does not override/is not overriden; and return the one that both overrides others and isn't
    // overriden otherwise.
    [[nodiscard]] const auto *base_component_type_info() const {
        assert(base_component_typeid.has_value() && "Set base component id first");
        const auto *res = engine->GetTypeInfoById(*base_component_typeid);
        assert(res != nullptr);
        return res;
    }
};

script_validation_result build_module(const char *name, CScriptBuilder &builder, ags_engine &engine) {
    if(!ags::check_call(builder.StartNewModule(engine.get(), name))) {
        return {
            .error_message = "Unrecoverable error while starting a new module.",
            .is_valid = false,
        };
    }
    {
        if(!ags::check_call(builder.AddSectionFromMemory(
               builtin_base_component_section_name,
               static_cast<const char *>(builtin_base_component_src),
               sizeof(builtin_base_component_src),
               0))) {
            return {
                .error_message = "Invalid filename or invalid preprocessor in script",
                .is_valid = false,
            };
        }
    };
    if(!ags::check_call(builder.BuildModule())) {
        return {
            .error_message = "Script contains error(s)",
            .is_valid = false,
        };
    }
    return {.is_valid = true};
}

struct load_base_component_result {
    std::decay_t<decltype(system_state::base_component_typeid)> type_index{std::nullopt};
    std::optional<std::string> error_message{std::nullopt};
    [[nodiscard]] bool is_ok() const {
        return type_index.has_value();
    }
};

load_base_component_result load_base_component(CScriptBuilder &builder, ags_engine &engine) {
    const auto build_mod_res = build_module("Stay3", builder, engine);
    if(!build_mod_res.is_valid) {
        return {
            .error_message = build_mod_res.error_message.value_or("Failed to build module"),
        };
    }
    const auto *mod = builder.GetModule();
    const auto type_count = mod->GetObjectTypeCount();
    for(auto i = 0u; i < type_count; ++i) {
        const auto *type_info = mod->GetObjectTypeByIndex(i);
        if(std::strcmp(type_info->GetName(), "Component") == 0) {
            return {.type_index = type_info->GetTypeId()};
        }
    }
    return {.error_message = "No type named \"Component\" found in base script"};
}

export class angelscript_system: public script_system<script_lang::angelscript> {
private:
    std::unique_ptr<system_state> m_state;
    angelscript_system_config m_config;
    std::unordered_map<script_id, component_script_info> m_scripts_info;
    std::unordered_map<entity, ags::entity_scripts_runner, entity_hasher, entity_equal> m_script_runners;
    std::unordered_set<entity, entity_hasher, entity_equal> m_marked_commits;

    system_state &state() {
        assert(m_state && "Uninitialized or failed initialization");
        return *m_state;
    }

    [[nodiscard]] static std::string build_module_name(script_id id) {
        return std::format("Module_{}", id);
    }

    scripts_operation_result flush_commits(tree_context &tree_ctx) {
        scripts_operation_result res{.is_ok = true};
        auto &&context = state().engine.context();
        for(auto en: m_marked_commits) {
            auto &runner = m_script_runners[en];
            const auto en_op_result = runner.commit_changes(tree_ctx, context, m_scripts_info);
            res.merge(en_op_result);
            if(runner.is_empty()) {
                m_script_runners.erase(en);
            }
        }
        return res;
    }

    [[nodiscard]] script_validation_result load_script_impl(script_id script_id, CScriptBuilder &loaded_builder) {
        if(!ags::check_call(loaded_builder.BuildModule())) {
            return {
                .error_message = "Script contains error(s). Check log for more info.",
                .is_valid = false,
            };
        }
        {
            // Inspect the module
            auto *mod = loaded_builder.GetModule();
            const asUINT type_count = mod->GetObjectTypeCount();
            const auto *base_component_type_info = state().base_component_type_info();
            const asITypeInfo *component_derives_ti{nullptr};
            unsigned int component_derives_count = 0;
            for(asUINT i = 0; i < type_count; ++i) {
                const auto *type_info = mod->GetObjectTypeByIndex(i);
                if(type_info->GetTypeId() == base_component_type_info->GetTypeId()) {
                    continue;
                }
                if(type_info->DerivesFrom(base_component_type_info)) {
                    ++component_derives_count;
                    component_derives_ti = type_info;
                }
            }
            if(component_derives_count != 1) {
                return {
                    .error_message = std::format("More or less than 1 type ({} types) derive from Component in script", component_derives_count),
                    .is_valid = false,
                };
            }
            assert(component_derives_ti != nullptr);
            const auto *name = component_derives_ti->GetName();
            {
                // Cache type info
                component_script_info script_info{.name = name};
                const auto ctor_count = component_derives_ti->GetFactoryCount();
                if(ctor_count <= 0) {
                    return {
                        .error_message = std::format("No factory method found on type \"{}\"", name),
                        .is_valid = false,
                    };
                }
                script_info.factory.acquire(component_derives_ti->GetFactoryByIndex(0));

                static constexpr auto acquire_script_func_ptr_visitor = +[](asIScriptFunction *func) {
                    return visit_helper{
                        [func](std::optional<ags::function> *op) {
                            op->operator=(func);
                        },
                        [func](ags::function *fw) {
                            fw->acquire(func);
                        }};
                };
                // So it turns out, `GetMethodByName` with `virtual = false` will return the method
                //  if it does not override and is not overriden; and otherwise return the one that
                // both overrides others and isn't overriden.
#define ACQUIRE_METHOD(var_name, script_name, will_use_base_fallback) \
    { \
        asIScriptFunction *(var_name) = component_derives_ti->GetMethodByName(#script_name, false); \
        if((var_name) == nullptr) { \
            return { \
                .error_message = "Missing \"" #script_name "\" method, this can happen if it is overloaded", \
                .is_valid = false, \
            }; \
        } \
        const auto is_base_method = (var_name)->GetObjectType()->GetTypeId() == base_component_type_info->GetTypeId(); \
        if((will_use_base_fallback) || !is_base_method) { \
            std::visit( \
                acquire_script_func_ptr_visitor(var_name), \
                std::variant<ags::function *, std::optional<ags::function> *>{&script_info.var_name}); \
        } \
    }
                ACQUIRE_METHOD(on_attached, onAttached, true);
                ACQUIRE_METHOD(on_detached, onDetached, true);
                ACQUIRE_METHOD(pre_lifecycle_setup, preLifecycleSetup, true);
                ACQUIRE_METHOD(maybe_update, update, false);
                ACQUIRE_METHOD(maybe_post_update, postUpdate, false);
                ACQUIRE_METHOD(maybe_input, input, false);
                ACQUIRE_METHOD(maybe_start, start, false);

#undef ACQUIRE_METHOD

                auto &&[it, ok] = m_scripts_info.emplace(script_id, std::move(script_info));
                assert(ok && "Failed to emplace new script info");
            }
            return {
                .is_valid = true,
                .name = name,
            };
        }
    }

public:
    angelscript_system(angelscript_system_config config): m_config{config} {}

protected:
    [[nodiscard]] scripts_operation_result initialize() override {
        try {
            m_state = std::make_unique<system_state>();
            const auto error_callback = +[](const asSMessageInfo *msg, void *) {
                switch(msg->type) {
                case asEMsgType::asMSGTYPE_ERROR:
                    log::error("Angelscript: ", msg->section, ":", msg->row, ":", msg->col, ": ", msg->message);
                    break;
                case asEMsgType::asMSGTYPE_INFORMATION:
                    log::info("Angelscript: ", msg->section, ":", msg->row, ":", msg->col, ": ", msg->message);
                    break;
                case asEMsgType::asMSGTYPE_WARNING:
                    log::warn("Angelscript: ", msg->section, ":", msg->row, ":", msg->col, ": ", msg->message);
                    break;
                default:
                    log::warn("Unimplemented log level:");
                    log::info("Angelscript: ", msg->section, ":", msg->row, ":", msg->col, ": ", msg->message);
                    break;
                };
            };
            auto &engine = state().engine;
            if(!ags::check_call(
                   engine->SetMessageCallback(asFUNCTION(error_callback), nullptr, asCALL_CDECL))) {
                return {
                    .error_message = "Failed to set engine error callback",
                    .is_ok = false,
                };
            }
            RegisterStdString(engine.get());
            RegisterScriptArray(engine.get(), true);
            RegisterScriptDictionary(engine.get());
            ags::register_all_types(engine, !m_config.strip_assertion);

            {
                const auto component_load_result = load_base_component(state().scripts_builder, engine);
                if(!component_load_result.is_ok()) {
                    return {
                        .error_message = std::format("Failed to load base component script:\n\t{}", component_load_result.error_message.value_or("No more detail")),
                        .is_ok = false,
                    };
                }
                state().base_component_typeid = component_load_result.type_index;
            }

            return {.is_ok = true};
        } catch(std::exception &e) {
            return {
                .error_message = e.what(),
                .is_ok = false,
            };
        }
    }

    [[nodiscard]] scripts_operation_result shutdown() override {
        m_script_runners.clear();
        m_scripts_info.clear();
        m_state.reset();
        return {.is_ok = true};
    }

    [[nodiscard]] script_validation_result load_script(const char *identifier, const char *content, script_id script_id) override {
        try {
            CScriptBuilder &sbuilder = state().scripts_builder;
            const auto &module_name = build_module_name(script_id);
            if(!ags::check_call(sbuilder.StartNewModule(state().engine.get(), module_name.c_str()))) {
                return {
                    .error_message = "Unrecoverable error while starting a new module.",
                    .is_valid = false,
                };
            }
            {
                std::string source{content};
                if(m_config.strip_assertion) {
                    auto stripped = ags::strip_assert_statements({
                        .source = source,
                    });
                    if(!stripped.is_ok) {
                        return {
                            .error_message = std::format("Failed to strip assertions: {}.",
                                                         stripped.error_message.value_or("No details")),
                            .is_valid = false,
                        };
                    }
                    source.swap(stripped.content.value());
                }
                if(!ags::check_call(sbuilder.AddSectionFromMemory(identifier, source.c_str()))) {
                    return {
                        .error_message = "Invalid filename or invalid preprocessor in script",
                        .is_valid = false,
                    };
                }
            }
            return load_script_impl(script_id, sbuilder);
        } catch(std::exception &e) {
            return {
                .error_message = e.what(),
                .is_valid = false,
            };
        }
    }

    [[nodiscard]] script_validation_result load_script(const path &filepath, script_id script_id) override {
        try {
            const auto content = read_file_as_str(filepath);
            const auto filepath_str = filepath.string();
            return load_script(filepath_str.c_str(), content.c_str(), script_id);
        } catch(std::exception &e) {
            return {
                .error_message = e.what(),
                .is_valid = false,
            };
        }
    }

    [[nodiscard]] scripts_operation_result update_all_scripts(tree_context &tree_ctx, float dt) override {
        scripts_operation_result result{.is_ok = true};
        result.merge(flush_commits(tree_ctx));
        auto &context = state().engine.context();
        for(auto &&[en, runner]: m_script_runners) {
            auto &&this_entity_result = runner.run<ags::lifecycle_method::update>(tree_ctx, m_scripts_info, context, dt);
            result.merge(this_entity_result);
        }
        result.merge(flush_commits(tree_ctx));
        return result;
    }

    [[nodiscard]] scripts_operation_result post_update_all_scripts(tree_context &tree_ctx, float dt) override {
        scripts_operation_result result{.is_ok = true};
        result.merge(flush_commits(tree_ctx));
        auto &context = state().engine.context();
        for(auto &&[en, runner]: m_script_runners) {
            auto &&this_entity_result = runner.run<ags::lifecycle_method::post_update>(
                tree_ctx, m_scripts_info, context, dt);
            result.merge(this_entity_result);
        }
        result.merge(flush_commits(tree_ctx));
        return result;
    }
    [[nodiscard]] scripts_operation_result input_all_scripts(tree_context &tree_ctx) override {
        scripts_operation_result result{.is_ok = true};
        result.merge(flush_commits(tree_ctx));
        auto &context = state().engine.context();
        for(auto &&[en, runner]: m_script_runners) {
            auto &&this_entity_result = runner.run<ags::lifecycle_method::input>(
                tree_ctx, m_scripts_info, context);
            result.merge(this_entity_result);
        }
        result.merge(flush_commits(tree_ctx));
        return result;
    }
    [[nodiscard]] scripts_operation_result attach_script(entity en, script_id script_id) override {
        auto &runner = m_script_runners[en];
        auto &script_info = m_scripts_info.at(script_id);
        auto &context = state().engine.context();
        auto result = runner.attach_component_type(en, script_id, script_info, context);
        if(result.is_ok) {
            m_marked_commits.insert(en);
        } else {
            result.error_message = std::format("Script: {}: {}.", script_info.name, result.error_message.value_or("No detail"));
        }
        return result;
    }

    [[nodiscard]] scripts_operation_result detach_script(entity en, script_id script_id) override {
        auto &runner = m_script_runners.at(en);
        auto &script_info = m_scripts_info.at(script_id);
        auto &context = state().engine.context();
        auto &&result = runner.detach_component_type(script_id);
        if(result.is_ok) {
            m_marked_commits.insert(en);
        }
        return result;
    }
};
} // namespace st