module;

#include <angelscript.h>

export module stay3.system.script.angelscript:comp_object;

import std;

namespace st::as {

void require_valid(int angelscript_result, const char *msg);

struct comp_object_deleter {
    static void operator()(asIScriptObject *obj) {
        if(obj != nullptr) {
            require_valid(obj->Release(), "Failed to release angelscript object");
        }
    }
};

export class comp_object {
    std::unique_ptr<asIScriptObject, comp_object_deleter> m_ptr;

public:
    comp_object(asIScriptObject *ptr): m_ptr{ptr} {
        if(ptr != nullptr) {
            ptr->AddRef();
        }
    }

    asIScriptObject *get() {
        return m_ptr.get();
    }

    [[nodiscard]] bool valid() const {
        return m_ptr != nullptr;
    }
};

} // namespace st::as