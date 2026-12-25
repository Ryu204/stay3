module stay3.system.script:component_typeinfo;

import std;

namespace st {

struct non_static_method {
};

struct lifecycle_methods {
};

struct component_typeinfo {
    std::string type_name;
    lifecycle_methods methods;
};
} // namespace st