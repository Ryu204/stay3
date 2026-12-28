export module stay3.system.script:types;

import std;
import stay3.core;
import stay3.system.script.angelscript;

export namespace st {

namespace script {

using id = strong_typedef<struct script_id_tag, std::uint32_t>::with_eq::with_hash;

} // namespace script

struct script_error: public as::angelscript_error {
    using angelscript_error::angelscript_error;
    script_error(angelscript_error&& base) : angelscript_error{std::move(base)} {}
};

} // namespace st