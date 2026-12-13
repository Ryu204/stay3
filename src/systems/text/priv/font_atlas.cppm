module;

export module stay3.system.text.priv:font_atlas;

import std;

import stay3.graphics.core;
import stay3.graphics.text;
import stay3.ecs;
import stay3.core;

export namespace st {

struct glyph_info {
    rect<unsigned int> texture_rect;
    glyph_metrics metrics;
};

class rect_packer {
public:
    rect_packer(unsigned int padding);
    ~rect_packer();
    rect_packer(rect_packer &&) noexcept;
    rect_packer(const rect_packer &) noexcept = delete;
    rect_packer &operator=(rect_packer &&) noexcept;
    rect_packer &operator=(const rect_packer &) noexcept = delete;

    void set_size(const vec2u &size);
    [[nodiscard]] const vec2u &size() const;
    [[nodiscard]] std::optional<rect<unsigned int>> pack(const vec2u &new_rect);

private:
    struct impl;
    impl *m_impl;
};

struct font_atlas {
    component_ref<texture_2d> texture_holder;
    std::unordered_map<font::glyph_index, std::size_t> available_glyphs;
    std::vector<glyph_info> glyph_data;
    rect_packer bin_packer{2};
};
} // namespace st