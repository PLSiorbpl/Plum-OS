#include "console.hpp"
#include "arch/x86_64/common/Common.hpp"

constexpr i32 BACKGROUND_COLOR = 0x0F0F0F;

console::console(framebuffer::framebuffer& fb): fb(fb) { }

void console::init() {
    auto info = fb.get_screen_info();
    rows = info.height / 16;
    cols = info.width / 8;
    set_color(Color::LightGray);
    clear();
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return -1;
}

void console::putc(char c) {
    if (pending_color) {
        pending_color = false;
        if (const int v = hex_value(c); v >= 0) {
            color = static_cast<Color>(v);
            return;
        }
        draw('&');
    }
    if (c == '&') {
        pending_color = true;
        return;
    }

    switch (c) {
        case '\n':
            newline();
            return;
        case '\r':
            cursor_x = 0;
            return;
        case '\b':
            if (cursor_x > 0)
                cursor_x--;
            else if (cursor_y > 0) {
                cursor_x = cols - 1;
                cursor_y--;
            }
            return;
        case '\t':
            cursor_x = (cursor_x + 8) & ~7u;
            if (cursor_x >= cols)
                newline();
            return;
        default:
            draw(c);
    }
}

void console::draw(char c) {
    fb.draw_glyph(c, cursor_x * 8, cursor_y * 16, color_to_rgb(color), BACKGROUND_COLOR);
    if (++cursor_x >= cols)
        newline();
}

void console::newline() {
    cursor_x = 0;
    if (++cursor_y >= rows) {
        fb.scroll_up(16, BACKGROUND_COLOR);
        cursor_y = rows - 1;
    }
}

void console::write(const char* s, u64 n) {
    const bool old = x64::get_INT_flag();
    x64::set_INT_flag(false);

    for (u64 i = 0; i < n; ++i)
        putc(s[i]);

    x64::set_INT_flag(old);
}

void console::clear() {
    const bool old = x64::get_INT_flag();
    x64::set_INT_flag(false);

    fb.clear(BACKGROUND_COLOR);

    x64::set_INT_flag(old);
}
