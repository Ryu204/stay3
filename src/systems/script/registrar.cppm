export module stay3.system.script:registrar;

import std;
import :types;

namespace st {

class registrar_impl;

namespace script {

export class registrar {
    std::reference_wrapper<registrar_impl> impl;

public:
    registrar(registrar_impl &impl);
    script::id from_memory(std::string content, std::string module_name);
    script::id from_file(
        std::filesystem::path filepath,
        std::optional<std::string> module_name = std::nullopt);
};

} // namespace script

} // namespace st