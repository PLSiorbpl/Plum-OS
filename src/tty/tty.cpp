#include "tty.hpp"
#include "std/printf.hpp"
#include "kernel/log.hpp"
#include "drivers/input/Keyboard.hpp"
#include "kernel/system.hpp"

namespace tty {
    void line_discipline::input_char(char c) {
        if (!mode.canonical) {
            ready[ready_tail++ % sizeof ready] = c;
            echo(c);
            return;
        }

        switch (c) {
            case '\b':
            case 0x7f:
                if (line_len) {
                    line_len--;
                    echo('\b');
                }
                return;

            case 0x15:
                while (line_len) {
                    line_len--;
                    echo('\b');
                }
                return;

            case 0x04:
                if (line_len == 0) {
                    eof = true;
                    return;
                }
                break;

            case 0x03: // Ctrl+C: later -> SIGINT
                line_len = 0;
                echo('^');
                echo('C');
                echo('\n');
                return;

            case '\n':
                if (line_len < sizeof line)
                    line[line_len++] = '\n';
                echo('\n');
                break;

            default:
                if (c < ' ' && c != '\t')
                    return;
                if (line_len < sizeof line - 1) {
                    line[line_len++] = c;
                    echo(c);
                }
                return;
        }

        for (u32 i = 0; i < line_len; ++i)
            ready[ready_tail++ % sizeof ready] = line[i];
        line_len = 0;
    }

    void line_discipline::echo(char c) {
        if (!mode.echo)
            return;

        if (c == '\b')
            out.write("\b \b", 3);
        else
            out.write(&c, 1);
    }

    i64 line_discipline::read(char* out, u64 size) {
        while (ready_head == ready_tail && !eof) {
            if (char c = kb::get_char())
                input_char(c);
        }

        if (ready_head == ready_tail) {
            eof = false;
            return 0;
        }

        u64 n = 0;
        while (n < size && ready_head != ready_tail) {
            char c = ready[ready_head++ % sizeof ready];
            out[n++] = c;
            if (mode.canonical && c == '\n')
                break;
        }
        return n;
    }

    i64 line_discipline::write(const char* buf, u64 size) {
        for (u64 i = 0; i < size; ++i)
           out.write(&buf[i], 1);
        return size;
    }
}
