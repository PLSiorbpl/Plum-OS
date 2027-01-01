#pragma once
#include "std/types.hpp"
#include "std/bitmap.hpp"
#include "std/forward.hpp"
#include "std/vector.hpp"
#include "key.hpp"
#include "std/Ring_Buffer.hpp"

namespace input {
    constexpr u32 REPEAT_DELAY_MS = 250;
    constexpr u32 REPEAT_PERIOD_MS = 33;

    enum class rel : u16 { X = 0, Y = 1, WHEEL = 8 };

    enum class event_type : u16 {
        SYN = 0x00,
        KEY = 0x01,
        REL = 0x02,
        ABS = 0x03,
        MSC = 0x04,
        SW = 0x05,
        LED = 0x11,
        SND = 0x12,
        REP = 0x14,
        FF = 0x15,
        PWR = 0x16,
        FF_STATUS = 0x17,
    };

    struct event {
        u64 time_ns;
        event_type type;
        u16 code;
        i32 value;
    };

    class device {
        public:
            explicit device(const char* name) : name(name) {}
            virtual ~device() = default;

            bool open();
            void close();
            void report(event_type, u16, i32);
            void report_key(key, bool);
            void sync();
            void tick(u64);

            // event methods
            virtual void set_leds(u8 leds) {}
            virtual void beep(u32 hz, u32 ms) {}
            virtual void set_repeat(u32 delay, u32 period) {}
        protected:
            virtual bool on_open()  { return true; }
            virtual void on_close() {}
            virtual void poll() {}

            const char* name;
        private:
            friend void register_device(device*);

            u32 id = 0;
            key repeat_key = key::NONE;
            u64 next_repeat_ms = 0;
            std::bitmap<768> keys = std::bitmap<768>();

            u32 users = 0;
            bool going_away = false;

            static constexpr u32 MAX_VALS = 16;
            struct value { u16 type, code; i32 value; };
            value vals[MAX_VALS];
            u32 num_vals = 0;

            bool ready = false;
    };

    extern std::vector<device*> devices;
    extern std::Ring_Buffer<event, 256> events_buffer;

    void register_device(device*);
    void unregister_device(device*);
    void tick();
    bool poll(event&);

    template <typename T, typename... Args>
    T* create_device(Args&&... args) {
        T* dev = new T(std::forward<Args>(args)...);
        register_device(dev);
        return dev;
    }
}
