#pragma once
#include "std/types.hpp"
#include "console.hpp"

namespace tty {
    struct termios {
        bool canonical = true;
        bool echo = true;
    };

    class line_discipline {
        public:
            line_discipline(console& console): out(console) {}
            ~line_discipline() = default;

            i64 read(char* out, u64 size);
            i64 write(const char* buf, u64 size);

            termios mode;
        private:
            console& out;

            void input_char(char c);
            void echo(char c);

            char line[256];
            u32 line_len = 0;

            char ready[512];
            u32 ready_head = 0;
            u32 ready_tail = 0;

            bool eof = false;
    };
}
