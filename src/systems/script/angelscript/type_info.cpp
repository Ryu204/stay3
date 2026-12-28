module;

#include <cassert>
#include <expected>
#include <angelscript.h>
#include <scriptbuilder/scriptbuilder.h>

module stay3.system.script.angelscript;

import std;
import :error;
import :special_methods;
import :reserved_keywords;

namespace st::as {

std::expected<std::reference_wrapper<const asITypeInfo>, angelscript_error> component_type_info::search_class(CScriptBuilder &builder, const asIScriptModule &built_module) {
    const auto type_count = built_module.GetObjectTypeCount();
    constexpr auto *component_tag = reserved_keywords::component::component_tag;
    for(auto i = 0u; i < type_count; ++i) {
        const auto *type = built_module.GetObjectTypeByIndex(i);
        assert(type != nullptr);
        const auto type_id = type->GetTypeId();
        const auto metadata_vec = builder.GetMetadataForType(type_id);
        for(const auto &metadata: metadata_vec) {
            if(metadata == component_tag) {
                return {*type};
            }
            return std::unexpected<angelscript_error>{
                std::format("Unexpected type level metadata \"{}\"", metadata),
            };
        }
    }
    return std::unexpected<angelscript_error>{
        std::format(
            "No type contains metadata \"{}\"", component_tag),
    };
}

std::expected<
    factory_func, angelscript_error>
component_type_info::search_factory(const asITypeInfo &type_info) {
    const auto default_factory_decl = std::format("{0}@ {0}()", type_info.GetName());
    auto *factory = type_info.GetFactoryByDecl(default_factory_decl.c_str());
    if(factory == nullptr) {
        return std::unexpected<angelscript_error>{
            "Component default factory is not defined",
        };
    }
    return {*factory};
}

std::expected<component_type_info, angelscript_error>
component_type_info::build_type_info(CScriptBuilder &builder, const asIScriptModule &built_module) {
    auto class_search_result = search_class(builder, built_module);
    if(!class_search_result) {
        return std::unexpected{std::move(class_search_result.error())};
    }
    const auto &type_info = class_search_result->get();

    const auto *name = type_info.GetName();

    auto factory_search_result = search_factory(type_info);
    if(!factory_search_result) {
        return std::unexpected{std::move(factory_search_result.error())};
    }

    return component_type_info{
        name,
        factory_search_result.value(),
    };
}

component_type_info::component_type_info(std::string name, factory_func factory)
    : name{std::move(name)}, factory{factory} {}

factory_func &component_type_info::get_factory() {
    return factory;
}

} // namespace st::as