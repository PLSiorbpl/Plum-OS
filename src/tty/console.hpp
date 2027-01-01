#pragma once
#include "std/types.hpp"
#include "drivers/video/framebuffer.hpp"

class console {
    public:
        console(framebuffer::framebuffer& fb);
        ~console() = default;

        void init();

        void draw(char c);
        void putc(char c);
        void write(const char* s, u64 n);
        void set_color(Color color) { this->color = color; }
        void clear();

    private:
        framebuffer::framebuffer& fb;
        u32 cols;
        u32 rows;
        u32 cursor_x = 0;
        u32 cursor_y = 0;
        Color color;
        bool pending_color = false;

        void newline();
};
