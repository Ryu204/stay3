module stay3.system.script;

import std;
import :types;
import :registrar_impl;

namespace st::script {

registrar::registrar(registrar_impl &impl): impl{impl} {}

script::id registrar::from_memory(std::string content, std::string module_name) {
    return impl.get().register_script_from_memory(
        as::script_source_memory{
            .content = std::move(content),
            .module_name = std::move(module_name),
        });
}

script::id registrar::from_file(
    std::filesystem::path filepath,
    std::optional<std::string> module_name) {
    return impl.get().register_script_from_file(
        std::move(filepath),
        std::move(module_name));
}

} // namespace st::script
