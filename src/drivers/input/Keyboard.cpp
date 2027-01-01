#include "Keyboard.hpp"

#include "kernel/system.hpp"
#include "input/input.hpp"

namespace kb {
    struct mods {
        bool shift = false;
        bool ctrl = false;
        bool alt = false;
        bool caps = false;
    };
    static mods mods;

    static input::key next_key() {
        input::event ev;
        while (input::poll(ev)) {
            if (ev.type != input::event_type::KEY)
                continue;

            const auto k = static_cast<input::key>(ev.code);
            const bool down = ev.value != 0;

            switch (k) {
                case input::key::LSHIFT:
                case input::key::RSHIFT:
                    mods.shift = down;
                    continue;
                case input::key::LCTRL:
                case input::key::RCTRL:
                    mods.ctrl = down;
                    continue;
                case input::key::LALT:
                case input::key::RALT:
                    mods.alt = down;
                    continue;
                case input::key::CAPSLOCK:
                    if (ev.value == 1) {
                        mods.caps = !mods.caps;
                        for (auto* d : input::devices)
                            d->set_leds(mods.caps ? 0b010 : 0);
                    }
                    continue;
                default: break;
            }

            if (ev.value == 0)
                continue;
            return k;
        }
        return input::key::NONE;
    }

    input::key get_key() {
        while (true) {
            if (const input::key k = next_key(); k != input::key::NONE)
                return k;
            systemPL::fb.swap();
            asm volatile("sti; hlt; cli" ::: "memory");
        }
    }

    input::key read_key() {
        return next_key();
    }

    char to_char(input::key k) {
        char c = ascii_map[u16(k)];
        if (c == 0)
            return 0;

        if (c >= 'a' && c <= 'z') {
            if (mods.shift != mods.caps)
                c -= 32;
        } else if (mods.shift) {
            c = shift_map[u16(k)] ? shift_map[u16(k)] : c;
        }
        return c;
    }

    char get_char() {
        while (true) {
            if (char c = to_char(get_key()))
                return c;
        }
    }
}
