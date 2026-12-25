export module stay3.system.script.angelscript:script_source;

import std;

export namespace st::as {

struct script_source_memory {
    std::string content;
    std::string module_name;
};
struct script_source_file {
    std::filesystem::path filepath;
    std::string module_name;
};
using script_source =
    std::variant<script_source_memory, script_source_file>;

} // namespace st::as