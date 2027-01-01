#pragma once
#include "types.hpp"

namespace std {
    constexpr u64 bits_to_u64s(const u64 bits) { return (bits + 63) / 64; }

    inline bool test_bit(const u64* words, const u64 bit) {
        return words[bit / 64] & (1ull << (bit % 64));
    }
    inline void set_bit(u64* words, const u64 bit)   { words[bit / 64] |=  (1ull << (bit % 64)); }
    inline void clear_bit(u64* words, const u64 bit) { words[bit / 64] &= ~(1ull << (bit % 64)); }
    inline void assign_bit(u64* words, const u64 bit, const bool value) {
        value ? set_bit(words, bit) : clear_bit(words, bit);
    }

    template <u64 N>
    struct bitmap {
        u64 words[bits_to_u64s(N)] = {};

        static constexpr u64 size() { return N; }

        [[nodiscard]] bool test(const u64 bit) const { return test_bit(words, bit); }
        void set(const u64 bit)                      { set_bit(words, bit); }
        void clear(const u64 bit)                    { clear_bit(words, bit); }
        void assign(const u64 bit, const bool value) { assign_bit(words, bit, value); }

        void clear_all() {
            for (auto& w : words) w = 0;
        }
    };
}
