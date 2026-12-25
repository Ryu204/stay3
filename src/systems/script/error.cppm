export module stay3.system.script:error;

import stay3.core;
import stay3.system.script.angelscript;

export namespace st {

struct script_error: public as::angelscript_error {
    using angelscript_error::angelscript_error;
};

} // namespace st