module;

#include <cassert>

export module stay3.system.script:comp_impl;

import stay3.system.script.angelscript;
import :types;

namespace st::script {

struct base_comp_impl {
    as::comp_object obj;

    base_comp_impl(as::comp_object obj): obj{std::move(obj)} {
        assert(this->obj.valid() && "Constructed with invalid object");
    }
};

template<script::id id>
struct comp_impl: base_comp_impl {
    using base_comp_impl::base_comp_impl;
    explicit comp_impl(base_comp_impl &&base): base_comp_impl{std::move(base)} {}
};

} // namespace st::script