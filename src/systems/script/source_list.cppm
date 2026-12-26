module;

#include <cassert>

export module stay3.system.script:source_list;

import std;
import :types;

namespace st::script {

template<id new_id, id... ids>
concept new_script_id = ((new_id != ids) && ...);

export struct source_file {
    std::filesystem::path filepath;
    std::optional<std::string> module_name;
};

export struct source_memory {
    std::string content;
    std::optional<std::string> module_name;
};

export using source = std::variant<source_file, source_memory>;

export template<id... ids>
class source_list {
    std::vector<source> m_sources;
    bool m_was_consumed{false};

public:
    source_list(std::vector<source> sources = {}): m_sources{std::move(sources)} {
        std::cout << sizeof...(ids) << ' ' << sources.size() << '\n';
        assert(sizeof...(ids) == m_sources.size() && "Mismatch runtime size");
    }

    template<id new_id>
        requires new_script_id<new_id, ids...>
    [[nodiscard]] source_list<ids..., new_id> file_source(
        std::filesystem::path filepath,
        std::optional<std::string> module_name = {}) && {
        assert(!m_was_consumed && "source list was already consumed");
        m_sources.emplace_back(
            std::in_place_type<source_file>,
            std::move(filepath),
            std::move(module_name));
        return {std::move(m_sources)};
    }

    template<id new_id>
        requires new_script_id<new_id, ids...>
    [[nodiscard]] source_list<ids..., new_id> memory_source(
        std::string content,
        std::optional<std::string> module_name = {}) && {
        assert(!m_was_consumed && "source list was already consumed");
        m_sources.emplace_back(
            std::in_place_type<source_memory>,
            std::move(content),
            std::move(module_name));
        return {std::move(m_sources)};
    }

    [[nodiscard]] std::vector<source> consume_content() && {
        assert(!m_was_consumed && "source list was already consumed");
        std::vector<source> res;
        std::move(m_sources).swap(res);
        return res;
    }
};

} // namespace st::script