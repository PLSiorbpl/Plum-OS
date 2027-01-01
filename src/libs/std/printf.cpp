#include "printf.hpp"

#include "string.hpp"
#include "arch/x86_64/syscall/syscall.hpp"
#include "drivers/video/framebuffer.hpp"
#include "kernel/system.hpp"

namespace std {
    namespace kernel {
        void printf(const char* text, ...) {
            __builtin_va_list args;
            __builtin_va_start(args, text);

            for (int i = 0; text[i] != '\0'; i++) {
                const char c = text[i];

                char num_buf[16];

                if (c == '%') {
                    const char arg = text[i + 1];
                    switch (arg) {
                        case 'c':
                            put_char(static_cast<char>(__builtin_va_arg(args, int)));
                            break;
                        case 's':
                            print(__builtin_va_arg(args, const char*));
                            break;
                        case 'l':
                            std::to_str(num_buf, __builtin_va_arg(args, long long));
                            print(num_buf);
                            break;
                        case 'i':
                        case 'd':
                            std::to_str(num_buf, __builtin_va_arg(args, int));
                            print(num_buf);
                            break;
                        case 'u':
                            std::to_str(num_buf, __builtin_va_arg(args, unsigned int));
                            print(num_buf);
                            break;
                        case 'x':
                            std::to_hex_str(num_buf, __builtin_va_arg(args, unsigned long long));
                            print(num_buf);
                            break;
                        case 'f':
                            std::to_str(num_buf, __builtin_va_arg(args, double));
                            print(num_buf);
                            break;

                        default: {
                            put_char(c);
                            continue;
                        }
                    }

                    i++;
                    continue;
                }

                put_char(c);
            }

            __builtin_va_end(args);
        }

        void print(const char *text) {
            for (int i = 0; text[i] != '\0'; i++) {
                put_char(text[i]);
            }
        }

        void put_char(const char c) {
            systemPL::screen.write(&c, 1);
        }
    }

    void printf(const char* text, const Output out, ...) {
        char buf[1024];
        size_t pos = 0;
        __builtin_va_list args;
        __builtin_va_start(args, out);

        for (int i = 0; text[i] != '\0'; i++) {
            const char c = text[i];

            if (pos >= 1024) {
                sys_write(1, buf, pos);
                pos = 0;
            }

            char num_buf[22];

            if (c == '%') {
                size_t size = 0;
                const char arg = text[i + 1];
                switch (arg) {
                    case 'c':
                        buf[pos++] = static_cast<const char>(__builtin_va_arg(args, int));
                        break;
                    case 's': {
                        const char *str = __builtin_va_arg(args, const char*);
                        const size_t len = std::strlen(str);

                        if (pos+len >= 1024) {
                            sys_write(1, buf, pos);
                            pos = 0;
                        }

                        for (size_t j = 0; j < len; j++) {
                            buf[pos++] = str[j];
                        }
                        break;
                    }
                    case 'l':
                        size = std::to_str(num_buf, __builtin_va_arg(args, long long));

                        if (pos+size >= 1024) {
                            sys_write(1, buf, pos);
                            pos = 0;
                        }

                        for (size_t j = 0; j < size; j++) {
                            buf[pos++] = num_buf[j];
                        }
                        break;
                    case 'i':
                    case 'd':
                        size = std::to_str(num_buf, __builtin_va_arg(args, int));

                        if (pos+size >= 1024) {
                            sys_write(1, buf, pos);
                            pos = 0;
                        }

                        for (size_t j = 0; j < size; j++) {
                            buf[pos++] = num_buf[j];
                        }
                        break;
                    case 'u':
                        size = std::to_str(num_buf, __builtin_va_arg(args, unsigned int));

                        if (pos+size >= 1024) {
                            sys_write(1, buf, pos);
                            pos = 0;
                        }

                        for (size_t j = 0; j < size; j++) {
                            buf[pos++] = num_buf[j];
                        }
                        break;
                    case 'x':
                        size = std::to_hex_str(num_buf, __builtin_va_arg(args, unsigned long long));

                        if (pos+size >= 1024) {
                            sys_write(1, buf, pos);
                            pos = 0;
                        }

                        for (size_t j = 0; j < size; j++) {
                            buf[pos++] = num_buf[j];
                        }
                        break;
                    case 'f':
                        size = std::to_str(num_buf, __builtin_va_arg(args, double));

                        if (pos+size >= 1024) {
                            sys_write(1, buf, pos);
                            pos = 0;
                        }

                        for (size_t j = 0; j < size; j++) {
                            buf[pos++] = num_buf[j];
                        }
                        break;

                    default: {
                        buf[pos++] = c;
                        continue;
                    }
                }

                i++;
                continue;
            }

            buf[pos++] = c;
        }

        buf[pos] = '\0';
        sys_write(1, buf, pos);

        __builtin_va_end(args);
    }
}
