#include "input.hpp"
#include "drivers/hpet/hpet.hpp"

namespace input {
    std::vector<device*> devices;
    std::Ring_Buffer<event, 256> events_buffer;

    void register_device(device* dev) {
        static u32 next_id = 1;
        dev->id = next_id++;
        dev->ready = true;

        devices.push_back(dev);
    }

    void unregister_device(device* dev) {
        for (auto i = 0; i < devices.size(); ++i) {
            if (devices.at(i) == dev) {
                devices.swap_remove(i);
                return;
            }
        }
    }

    void tick() {
        u64 now = hpet::now_ms();
        for (auto i = 0; i < devices.size(); ++i)
            devices.at(i)->tick(now);
    }

    bool poll(event& out) {
        tick();
        return events_buffer.pop(out);
    }

    void device::report_key(key code, bool pressed) {
        if (keys.test(u16(code)) == pressed)
            return;
        keys.assign(u16(code), pressed);
        report(event_type::KEY, u16(code), pressed ? 1 : 0);

        u64 now = hpet::now_ms();
        if (pressed) {
            repeat_key = code;
            next_repeat_ms = now + REPEAT_DELAY_MS;
        } else {
            repeat_key = key::NONE;
        }
    }

    void device::report(event_type type, u16 code, i32 value) {
        if (num_vals == MAX_VALS)
            sync();
        vals[num_vals++] = { u16(type), code, value };
    }

    void device::sync() {
        u64 now = hpet::now_ns();
        for (u32 i = 0; i < num_vals; ++i)
            events_buffer.push({ now, event_type(vals[i].type), vals[i].code, vals[i].value });
        events_buffer.push({ now, event_type::SYN, 0, 0 });
        num_vals = 0;
    }

    void device::close() {
        if (users > 0 && --users == 0) {
            going_away = true;
            on_close();
        }
    }

    bool device::open() {
         if (users++ == 0 && !going_away && !on_open()) {
             users--;
             return false;
         }
         return true;
    }

    void device::tick(u64 now_ms) {
        if (repeat_key == key::NONE || now_ms < next_repeat_ms)
            return;

        report(event_type::KEY, u16(repeat_key), 2);
        sync();
        next_repeat_ms = now_ms + REPEAT_PERIOD_MS;
        poll();
    }
}
