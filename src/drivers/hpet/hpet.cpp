#include "hpet.hpp"

#include "arch/x86_64/common/Common.hpp"
#include "kernel/log.hpp"
#include "kernel/memory/Paging.hpp"
#include "kernel/system.hpp"
#include "kernel/memory/mem_helper.hpp"
#include "uacpi/acpi.h"

namespace hpet {
    volatile u64* hpet_base = nullptr;
    volatile u32 used_vectors = 0;
    timer timers[32];
    volatile bool is_timer_armed[32];

    void timer::init(const u8 num) {
        timer_num = num;
        timer_configuration_register config {};
        config.raw = *read(TIMER_N_CONFIGURATION_REGISTER);

        config.enable_interrupts = true;
        config.interrupt_type = 0;
        config.enable_32b = false;
        config.enable_fsb = false;
        config.enable_periodic = false;
        vec = 0xFF;
        for (auto i = 0; i < 32; i++) {
            if ((config.supported_interrupt_vectors & (1 << i)) && !(used_vectors & (1 << i))) {
                used_vectors |= (1 << i);
                vec = i;
                config.ioapic_route = vec;

                IDT::Install_handler([](const IDT::ISR_Registers* regs) {
                    const u8 gsi = regs->int_no - 32;
                    for (auto j = 0; j < 32; j++) {
                        if (timers[j].exists && timers[j].vec == gsi) {
                            is_timer_armed[j] = false;
                            break;
                        }
                    }
                }, vec, false);
                break;
            }
        }

        if (vec == 0xFF) {
            log::warn("[ HPET ] No available GSI for timer %u", timer_num);
            return;
        }

        write(TIMER_N_CONFIGURATION_REGISTER, config.raw);
        exists = true;
    }

    void timer::set(const u64 value) const {
        is_timer_armed[timer_num] = true;
        write(TIMER_N_VALUE_REGISTER, value);
    }

    volatile u64* timer::read(const u64 offset) const {
        return reinterpret_cast<volatile u64*>(reinterpret_cast<u64>(hpet_base) + offset + 0x20 * timer_num);
    }

    void timer::write(const u64 offset, const u64 value) const {
        *reinterpret_cast<volatile u64*>(reinterpret_cast<u64>(hpet_base) + offset + 0x20 * timer_num) = value;
    }

    volatile u64* read(const u64 offset) {
       return reinterpret_cast<volatile u64*>(reinterpret_cast<u64>(hpet_base) + offset);
    }

    void write(const u64 offset, const u64 value) {
        *reinterpret_cast<volatile u64*>(reinterpret_cast<u64>(hpet_base) + offset) = value;
    }

    bool init() {
        log::info("[ HPET ] Initializing HPET...");
        auto table = drivers::acpi::acpi::acpi::find_table(ACPI_HPET_SIGNATURE);
        auto* hpet = static_cast<acpi_hpet*>(table.ptr);
        if (hpet == nullptr) {
            log::warn("[ HPET ] No HPET found.");
            return false;
        }

        log::success("[ HPET ] Found HPET Device!");

        auto physical_address = hpet->address.address;
        auto virtual_address = to_virtual(physical_address);
        Paging::MapMemory(&Paging::kernel_space, virtual_address, physical_address, 0x1000, Paging::Profile::MMIO);
        hpet_base = reinterpret_cast<volatile u64*>(virtual_address);

        capability_register cap {};
        cap.raw = *read(CAPABILITY_REGISTER_OFFSET);
        configuration_register conf {};
        conf.raw = *read(CONFIGURATION_REGISTER_OFFSET);

        if (!cap.supports_64b)
            log::warn("[ HPET ] Main counter is 32-bit only; it will wrap (~5 min at 14.3 MHz).");

        period_fs = cap.counter_clock_period;
        frequency = 1000000000000000ULL / cap.counter_clock_period;
        ticks_per_ms = frequency / 1000;
        ticks_per_us = frequency / 1000000;
        log::info("[ HPET ] Frequency set to %l, with %l ticks per ms and %l ticks per microsecond.", frequency, ticks_per_ms, ticks_per_us);

        // The main counter may only be written while the HPET is halted.
        conf.enabled = false;
        write(CONFIGURATION_REGISTER_OFFSET, conf.raw);
        write(MAIN_COUNTER_REGISTER_OFFSET, 0);
        conf.enabled = true;
        write(CONFIGURATION_REGISTER_OFFSET, conf.raw);

        auto n = cap.num_timers;
        log::info("[ HPET ] Initializing %u timers...", n + 1);
        for (size_t i = 0; i <= n; i++) {
            timers[i].init(i);
        }

        return true;
    }

    u64 now() {
        return *read(MAIN_COUNTER_REGISTER_OFFSET);
    }

    u64 ticks_to_ns(const u64 ticks) {
        constexpr u64 FS_PER_NS = 1000000;
        const u64 q = ticks / FS_PER_NS;
        const u64 r = ticks % FS_PER_NS;
        return q * period_fs + (r * period_fs) / FS_PER_NS;
    }

    u64 ns_to_ticks(const u64 ns) {
        constexpr u64 FS_PER_NS = 1000000;
        const u64 p = period_fs;
        return (ns / p) * FS_PER_NS + ((ns % p) * FS_PER_NS) / p;
    }

    u64 now_ns() {
        return ticks_to_ns(now());
    }

    u64 now_us() {
        return now_ns() / 1000;
    }

    u64 now_ms() {
        return now_ns() / 1000000;
    }

    void sleep(const u64 ticks) {
        const u64 HPET_MIN_DELTA = 10*ticks_per_us;
        for (u8 i = 0; i < 32; i++) {
            auto& timer = timers[i];
            if (!timer.does_exists() || is_timer_armed[i] == true)
                continue;

            const u64 target = *read(MAIN_COUNTER_REGISTER_OFFSET) + ticks + HPET_MIN_DELTA;
            timer.set(target);

            while (is_timer_armed[i] == true) {
                if (*read(MAIN_COUNTER_REGISTER_OFFSET) >= target) {
                    is_timer_armed[i] = false;
                    break;
                }
                x64::halt();
            }
            break;
        }
    }

    void sleep_ms(const u64 ms) {
        sleep(ns_to_ticks(ms * 1000000));
    }

    void sleep_us(const u64 us) {
        sleep(ns_to_ticks(us * 1000));
    }
}
