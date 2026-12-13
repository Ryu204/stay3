module;

#include <cassert>
#include <stb_rect_pack.h>

module stay3.system.text.priv;

import std;

import stay3.graphics.core;
import stay3.graphics.text;
import stay3.ecs;
import stay3.core;

namespace st {

struct rect_packer::impl {
    unsigned int padding;
    vec2u current_size;
    std::vector<stbrp_node> nodes;
    stbrp_context context;
};

rect_packer::rect_packer(unsigned int padding)
    : m_impl{new impl{padding}} {}

rect_packer::~rect_packer() {
    delete m_impl;
}

rect_packer::rect_packer(rect_packer &&other) noexcept
    : m_impl{other.m_impl} {
    other.m_impl = nullptr;
}

rect_packer &rect_packer::operator=(rect_packer &&other) noexcept {
    if(m_impl == other.m_impl) return *this;

    auto *temp = other.m_impl;
    other.m_impl = nullptr;
    delete m_impl;
    m_impl = temp;
    return *this;
}

void rect_packer::set_size(const vec2u &size) {
    assert(size.x > 0 && size.y > 0);
    assert(m_impl);
    auto &nodes = m_impl->nodes;
    nodes.resize(size.x);
    stbrp_init_target(&m_impl->context, static_cast<int>(size.x), static_cast<int>(size.y), nodes.data(), static_cast<int>(nodes.size()));
    m_impl->current_size = size;
}

const vec2u &rect_packer::size() const {
    assert(m_impl);
    return m_impl->current_size;
}

std::optional<rect<unsigned int>> rect_packer::pack(const vec2u &new_rect) {
    assert(m_impl);
    stbrp_rect stbrect{
        .w = static_cast<int>((m_impl->padding * 2) + new_rect.x),
        .h = static_cast<int>((m_impl->padding * 2) + new_rect.y),
        .was_packed = 0,
    };
    const auto result = stbrp_pack_rects(
        &m_impl->context,
        &stbrect,
        1);
    if(result != 1) {
        return std::nullopt;
    }
    return rect<unsigned int>{
        .position = {stbrect.x + m_impl->padding, stbrect.y + m_impl->padding},
        .size = new_rect,
    };
}

} // namespace st