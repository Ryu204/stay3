module;

#include <angelscript.h>

module stay3.system.script.angelscript:convert;

import stay3.core;

namespace st::as {
log::level convert(asEMsgType msg_type) {
    switch(msg_type) {
    case asEMsgType::asMSGTYPE_ERROR:
        return log::level::error;
    case asEMsgType::asMSGTYPE_INFORMATION:
        return log::level::info;
    case asEMsgType::asMSGTYPE_WARNING:
        return log::level::warn;
    default:
        log::warn("Unimplemented angelscript message type: ", msg_type);
        return log::level::info;
    }
}
} // namespace st::as