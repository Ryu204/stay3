module;

#include <cassert>
#include <mcpp/unique_any.hpp>

export module stay3.core:any_map;

import std;

namespace st {

using key_type = std::size_t;

template<typename id>
concept any_map_key = requires(id key) { static_cast<key_type>(key); };

export class any_map {
public:
    using key_type = st::key_type;

    template<typename type, typename... args>
    type &emplace(args &&...arguments) {
        auto type_id = std::type_index{typeid(type)};
        assert(!m_variables.contains(type_id) && "Type already exists!");
        auto &&[iter, ok] = m_variables.emplace(type_id, mcpp::make_unique_any<type>(std::forward<args>(arguments)...));
        assert(ok);
        return mcpp::any_cast<type &>(iter->second);
    }

    template<typename type, any_map_key id, typename... args>
    type &emplace_as(id key, args &&...arguments) {
        auto &type_map = m_named_variables[static_cast<key_type>(key)];
        auto type_id = std::type_index{typeid(type)};
        assert(!type_map.contains(type_id) && "Named variable already exists!");
        auto &&[iter, ok] = type_map.emplace(type_id, mcpp::make_unique_any<type>(std::forward<args>(arguments)...));
        assert(ok);
        return mcpp::any_cast<type &>(iter->second);
    }

    template<typename type>
    const type &get() const {
        const std::type_index key{typeid(type)};
        assert(m_variables.contains(key) && "This type has not been emplaced to the map");
        return mcpp::any_cast<const type &>(m_variables.at(key));
    }

    template<typename type>
    type &get() {
        return const_cast<type &>(std::as_const(*this).get<type>());
    }

    template<typename type, any_map_key id>
    const type &get(id key) const {
        const auto &type_map = m_named_variables.at(static_cast<key_type>(key));
        return mcpp::any_cast<const type &>(type_map.at(std::type_index{typeid(type)}));
    }

    template<typename type>
    void erase() {
        m_variables.erase(std::type_index{typeid(type)});
    }

    template<typename type, any_map_key id>
    void erase(id key) {
        auto it = m_named_variables.find(static_cast<key_type>(key));
        if(it != m_named_variables.end()) {
            it->second.erase(std::type_index{typeid(type)});
            if(it->second.empty()) {
                m_named_variables.erase(it);
            }
        }
    }

    void clear() {
        m_variables.clear();
        m_named_variables.clear();
    }

private:
    std::unordered_map<std::type_index, mcpp::unique_any> m_variables;
    std::unordered_map<key_type, std::unordered_map<std::type_index, mcpp::unique_any>> m_named_variables;
};
} // namespace st
