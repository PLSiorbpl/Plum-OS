#pragma once
#include "std/math_types.hpp"
#include "std/types.hpp"

struct Framebuffer;

namespace framebuffer {
    struct screen_info {
        void *base;
        u32 width;
        u32 height;
        u32 pitch;
    };

    struct framebuffer_info {
        void* base;
        u32 width;
        u32 height;
        u32 pixels_in_scanline;
        u64 size;
    };

    class framebuffer {
    public:
        framebuffer() = default;
        ~framebuffer() = default;
        void init(framebuffer_info framebuffer);

        void swap();
        void clear(u32 color = 0x0F0F0F);
        void set_pixel(u32 x, u32 y, u32 color) const;
        void draw_glyph(char c, u32 x, u32 y, u32 color, u32 bg_color);
        void scroll_up(u32 pixels, u32 color);

        [[nodiscard]] screen_info get_screen_info() const { return {info.base, info.width, info.height, static_cast<u32>(info.size)/info.height}; }
    private:
        bool initialized = false;
        bool is_dirty = true;

        u32* back_buffer {};
        u32* front_buffer {};
        framebuffer_info info {};
    };
}
