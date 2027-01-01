// ReSharper disable CppDFANullDereference
#include "framebuffer.hpp"

#include "glyphs.hpp"
#include "arch/x86_64/common/Common.hpp"
#include "kernel/log.hpp"
#include "kernel/memory/Paging.hpp"
#include "kernel/memory/heap.hpp"
#include "kernel/memory/mem_helper.hpp"
#include "libc/memory.hpp"

namespace framebuffer {
    void framebuffer::init(framebuffer_info framebuffer) {
        if (!framebuffer.base)
            return;
        info = framebuffer;

        front_buffer = static_cast<u32*>(framebuffer.base);
        back_buffer = static_cast<u32*>(heap::malloc(info.size));
        Paging::MapMemory(&Paging::kernel_space,
            reinterpret_cast<u64>(framebuffer.base),
            to_physical(reinterpret_cast<u64>(framebuffer.base)),
            framebuffer.size,
            Paging::Profile::VramWC
        );
        initialized = true;
        swap();
    }

    void framebuffer::swap() {
        if (!initialized || !is_dirty)
            return;
        memcpy(front_buffer, back_buffer, info.size);
        is_dirty = false;
    }

    void framebuffer::clear(const u32 color) {
        memset32(back_buffer, color, info.height * info.pixels_in_scanline);
        is_dirty = true;
    }

    void framebuffer::set_pixel(const u32 x, const u32 y, const u32 color) const {
        back_buffer[(y * info.pixels_in_scanline) + x] = color;
    }

    void framebuffer::draw_glyph(const char c, const u32 x, const u32 y, const u32 color, const u32 bg_color) {
        if (!initialized)
            return;
        is_dirty = true;
        const u8* glyph = glyph::get(c);
        for (int row = 0; row < 16; row++) {
            if (y + row >= info.height)
                break;
            for (int col = 0; col < 8; col++) {
                if (x + col >= info.width)
                    break;
                const bool set = glyph[row] & (0b10000000 >> col);
                set_pixel(x + col, y + row, set ? color : bg_color);
            }
        }
    }

    void framebuffer::scroll_up(u32 pixels, u32 color) {
        if (!initialized || pixels == 0)
            return;

        if (pixels >= info.height) {
            clear(color);
            return;
        }

        const uint32_t pitch = info.pixels_in_scanline;
        memmove(back_buffer, back_buffer + pixels * pitch, (info.height - pixels) * pitch * sizeof(u32));
        memset32(back_buffer + (info.height - pixels) * pitch, color, pixels * pitch);
        is_dirty = true;
    }
}
