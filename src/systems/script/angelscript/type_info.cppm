module;

#include <angelscript.h>
#include <scriptbuilder/scriptbuilder.h>

export module stay3.system.script.angelscript:type_info;

import std;
import :error;
import :special_methods;

namespace st::as {

export struct component_type_info {
private:
    std::string name;
    factory_func factory;

    [[nodiscard]] static std::expected<
        std::reference_wrapper<const asITypeInfo>, angelscript_error>
    search_class(CScriptBuilder &builder, const asIScriptModule &built_module);

    [[nodiscard]] static std::expected<
        factory_func, angelscript_error>
    search_factory(const asITypeInfo &type_info);

    component_type_info(std::string name, factory_func factory);

public:
    /** @brief Searches the component class definition in the module and builds its host-side representation */
    static std::expected<component_type_info, angelscript_error> build_type_info(
        CScriptBuilder &builder,
        const asIScriptModule &built_module);

    [[nodiscard]] factory_func &get_factory();
};

} // namespace st::as