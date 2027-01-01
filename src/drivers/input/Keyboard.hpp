#pragma once
#include "std/Ring_Buffer.hpp"
#include "input/key.hpp"

namespace kb {
    struct AsciiMap {
        char data[u16(input::key::MAX) + 1];
    };

    constexpr AsciiMap build_ascii_map() {
        AsciiMap m {};
        m.data[u16(input::key::ESC)]          = '\x1b';
        m.data[u16(input::key::ALPHA_1)]      = '1';
        m.data[u16(input::key::ALPHA_2)]      = '2';
        m.data[u16(input::key::ALPHA_3)]      = '3';
        m.data[u16(input::key::ALPHA_4)]      = '4';
        m.data[u16(input::key::ALPHA_5)]      = '5';
        m.data[u16(input::key::ALPHA_6)]      = '6';
        m.data[u16(input::key::ALPHA_7)]      = '7';
        m.data[u16(input::key::ALPHA_8)]      = '8';
        m.data[u16(input::key::ALPHA_9)]      = '9';
        m.data[u16(input::key::ALPHA_0)]      = '0';
        m.data[u16(input::key::MINUS)]        = '-';
        m.data[u16(input::key::EQUAL)]        = '=';
        m.data[u16(input::key::BACKSPACE)]    = '\b';
        m.data[u16(input::key::TAB)]          = '\t';
        m.data[u16(input::key::Q)]            = 'q';
        m.data[u16(input::key::W)]            = 'w';
        m.data[u16(input::key::E)]            = 'e';
        m.data[u16(input::key::R)]            = 'r';
        m.data[u16(input::key::T)]            = 't';
        m.data[u16(input::key::Y)]            = 'y';
        m.data[u16(input::key::U)]            = 'u';
        m.data[u16(input::key::I)]            = 'i';
        m.data[u16(input::key::O)]            = 'o';
        m.data[u16(input::key::P)]            = 'p';
        m.data[u16(input::key::LBRACKET)]     = '[';
        m.data[u16(input::key::RBRACKET)]     = ']';
        m.data[u16(input::key::ENTER)]        = '\n';
        m.data[u16(input::key::A)]            = 'a';
        m.data[u16(input::key::S)]            = 's';
        m.data[u16(input::key::D)]            = 'd';
        m.data[u16(input::key::F)]            = 'f';
        m.data[u16(input::key::G)]            = 'g';
        m.data[u16(input::key::H)]            = 'h';
        m.data[u16(input::key::J)]            = 'j';
        m.data[u16(input::key::K)]            = 'k';
        m.data[u16(input::key::L)]            = 'l';
        m.data[u16(input::key::SEMICOLON)]    = ';';
        m.data[u16(input::key::APOSTROPHE)]   = '\'';
        m.data[u16(input::key::GRAVE)]        = '`';
        m.data[u16(input::key::BACKSLASH)]    = '\\';
        m.data[u16(input::key::Z)]            = 'z';
        m.data[u16(input::key::X)]            = 'x';
        m.data[u16(input::key::C)]            = 'c';
        m.data[u16(input::key::V)]            = 'v';
        m.data[u16(input::key::B)]            = 'b';
        m.data[u16(input::key::N)]            = 'n';
        m.data[u16(input::key::M)]            = 'm';
        m.data[u16(input::key::COMMA)]        = ',';
        m.data[u16(input::key::DOT)]          = '.';
        m.data[u16(input::key::SLASH)]        = '/';
        m.data[u16(input::key::SPACE)]        = ' ';
        m.data[u16(input::key::ISO_EXTRA)]    = '\\';
        m.data[u16(input::key::KP_ASTERISK)]  = '*';
        m.data[u16(input::key::KP_MINUS)]     = '-';
        m.data[u16(input::key::KP_PLUS)]      = '+';
        m.data[u16(input::key::KP_SLASH)]     = '/';
        m.data[u16(input::key::KP_ENTER)]     = '\n';
        m.data[u16(input::key::KP_7)]         = '7';
        m.data[u16(input::key::KP_8)]         = '8';
        m.data[u16(input::key::KP_9)]         = '9';
        m.data[u16(input::key::KP_4)]         = '4';
        m.data[u16(input::key::KP_5)]         = '5';
        m.data[u16(input::key::KP_6)]         = '6';
        m.data[u16(input::key::KP_1)]         = '1';
        m.data[u16(input::key::KP_2)]         = '2';
        m.data[u16(input::key::KP_3)]         = '3';
        m.data[u16(input::key::KP_0)]         = '0';
        m.data[u16(input::key::KP_DOT)]       = '.';
        m.data[u16(input::key::KP_EQUAL)]     = '=';
        m.data[u16(input::key::DELETE)]       = '\x7f';
        return m;
    }

    constexpr AsciiMap build_shift_map() {
        AsciiMap m {};
        m.data[u16(input::key::ALPHA_1)]      = '!';
        m.data[u16(input::key::ALPHA_2)]      = '@';
        m.data[u16(input::key::ALPHA_3)]      = '#';
        m.data[u16(input::key::ALPHA_4)]      = '$';
        m.data[u16(input::key::ALPHA_5)]      = '%';
        m.data[u16(input::key::ALPHA_6)]      = '^';
        m.data[u16(input::key::ALPHA_7)]      = '&';
        m.data[u16(input::key::ALPHA_8)]      = '*';
        m.data[u16(input::key::ALPHA_9)]      = '(';
        m.data[u16(input::key::ALPHA_0)]      = ')';
        m.data[u16(input::key::MINUS)]        = '_';
        m.data[u16(input::key::EQUAL)]        = '+';
        m.data[u16(input::key::LBRACKET)]     = '{';
        m.data[u16(input::key::RBRACKET)]     = '}';
        m.data[u16(input::key::SEMICOLON)]    = ':';
        m.data[u16(input::key::APOSTROPHE)]   = '"';
        m.data[u16(input::key::GRAVE)]        = '~';
        m.data[u16(input::key::BACKSLASH)]    = '|';
        m.data[u16(input::key::COMMA)]        = '<';
        m.data[u16(input::key::DOT)]          = '>';
        m.data[u16(input::key::SLASH)]        = '?';
        m.data[u16(input::key::ISO_EXTRA)]    = '|';
        return m;
    }

    inline constexpr AsciiMap ascii_map_storage = build_ascii_map();
    inline constexpr const char* ascii_map = ascii_map_storage.data;

    inline constexpr AsciiMap shift_map_storage = build_shift_map();
    inline constexpr const char* shift_map = shift_map_storage.data;

    input::key get_key();
    input::key read_key();

    char get_char();

    char to_char(input::key k);
}
