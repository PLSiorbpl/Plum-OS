#include "keyboard.hpp"
#include "drivers/usb/xhci/xHCI.hpp"

namespace USB {
    using input::key;

    struct hid_key_table { key data[256]; };

    static constexpr hid_key_table build_hid_to_key() {
        hid_key_table t {};
        auto set = [&t](const u8 usage, const key k) { t.data[usage] = k; };

        const key letters[26] = {
            key::A, key::B, key::C, key::D, key::E, key::F, key::G, key::H, key::I,
            key::J, key::K, key::L, key::M, key::N, key::O, key::P, key::Q, key::R,
            key::S, key::T, key::U, key::V, key::W, key::X, key::Y, key::Z,
        };
        for (u8 i = 0; i < 26; ++i) set(0x04 + i, letters[i]);

        // 1..9, 0
        const key digits[10] = {
            key::ALPHA_1, key::ALPHA_2, key::ALPHA_3, key::ALPHA_4, key::ALPHA_5,
            key::ALPHA_6, key::ALPHA_7, key::ALPHA_8, key::ALPHA_9, key::ALPHA_0,
        };
        for (u8 i = 0; i < 10; ++i) set(0x1E + i, digits[i]);

        set(0x28, key::ENTER);      set(0x29, key::ESC);        set(0x2A, key::BACKSPACE);
        set(0x2B, key::TAB);        set(0x2C, key::SPACE);      set(0x2D, key::MINUS);
        set(0x2E, key::EQUAL);      set(0x2F, key::LBRACKET);   set(0x30, key::RBRACKET);
        set(0x31, key::BACKSLASH);  set(0x32, key::BACKSLASH);  // 0x32 = non-US '#', Linux maps it to backslash
        set(0x33, key::SEMICOLON);  set(0x34, key::APOSTROPHE); set(0x35, key::GRAVE);
        set(0x36, key::COMMA);      set(0x37, key::DOT);        set(0x38, key::SLASH);
        set(0x39, key::CAPSLOCK);

        const key fkeys[12] = {
            key::F1, key::F2, key::F3, key::F4, key::F5, key::F6,
            key::F7, key::F8, key::F9, key::F10, key::F11, key::F12,
        };
        for (u8 i = 0; i < 12; ++i) set(0x3A + i, fkeys[i]);

        set(0x46, key::SYSRQ);      set(0x47, key::SCROLLLOCK); set(0x48, key::PAUSE);
        set(0x49, key::INSERT);     set(0x4A, key::HOME);       set(0x4B, key::PAGEUP);
        set(0x4C, key::DELETE);     set(0x4D, key::END);        set(0x4E, key::PAGEDOWN);
        set(0x4F, key::RIGHT);      set(0x50, key::LEFT);       set(0x51, key::DOWN);
        set(0x52, key::UP);

        set(0x53, key::NUMLOCK);    set(0x54, key::KP_SLASH);   set(0x55, key::KP_ASTERISK);
        set(0x56, key::KP_MINUS);   set(0x57, key::KP_PLUS);    set(0x58, key::KP_ENTER);
        set(0x59, key::KP_1);       set(0x5A, key::KP_2);       set(0x5B, key::KP_3);
        set(0x5C, key::KP_4);       set(0x5D, key::KP_5);       set(0x5E, key::KP_6);
        set(0x5F, key::KP_7);       set(0x60, key::KP_8);       set(0x61, key::KP_9);
        set(0x62, key::KP_0);       set(0x63, key::KP_DOT);

        set(0x64, key::ISO_EXTRA);  set(0x65, key::MENU);       set(0x66, key::POWER);
        set(0x67, key::KP_EQUAL);

        const key fkeys2[12] = {
            key::F13, key::F14, key::F15, key::F16, key::F17, key::F18,
            key::F19, key::F20, key::F21, key::F22, key::F23, key::F24,
        };
        for (u8 i = 0; i < 12; ++i) set(0x68 + i, fkeys2[i]);

        set(0x7F, key::MUTE);       set(0x80, key::VOLUMEUP);   set(0x81, key::VOLUMEDOWN);

        set(0xE0, key::LCTRL);      set(0xE1, key::LSHIFT);     set(0xE2, key::LALT);
        set(0xE3, key::LSUPER);     set(0xE4, key::RCTRL);      set(0xE5, key::RSHIFT);
        set(0xE6, key::RALT);       set(0xE7, key::RSUPER);
        return t;
    }

    static constexpr hid_key_table hid_to_key = build_hid_to_key();

    static constexpr key hid_modifier_keys[8] = {
        key::LCTRL, key::LSHIFT, key::LALT, key::LSUPER,
        key::RCTRL, key::RSHIFT, key::RALT, key::RSUPER,
    };

    static bool contains(const u8 (&keys)[6], const u8 usage) {
        for (const u8 k : keys)
            if (k == usage) return true;
        return false;
    }

    void usb_keyboard::on_report(const u8* report) {
        hid_boot_report now {};
        now.modifiers = report[0];
        for (int i = 0; i < 6; ++i) now.keys[i] = report[2 + i];

        if (now.keys[0] == 0x01) return;

        const u8 changed = now.modifiers ^ m_prev.modifiers;
        for (u8 bit = 0; bit < 8; ++bit) {
            if (changed & (1u << bit))
                report_key(hid_modifier_keys[bit], now.modifiers & (1u << bit));
        }

        for (const u8 usage : m_prev.keys) {
            if (usage < 0x04 || contains(now.keys, usage)) continue;
            if (const key k = hid_to_key.data[usage]; k != key::NONE)
                report_key(k, false);
        }

        for (const u8 usage : now.keys) {
            if (usage < 0x04 || contains(m_prev.keys, usage)) continue;
            if (const key k = hid_to_key.data[usage]; k != key::NONE)
                report_key(k, true);
        }

        m_prev = now;
        sync();
    }

    void usb_keyboard::release_all() {
        const hid_boot_report empty {};
        on_report(reinterpret_cast<const u8*>(&empty));
    }
}
