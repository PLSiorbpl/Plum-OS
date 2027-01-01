#include "ps2.hpp"

#include <asm-generic/errno-base.h>
#include "libc/memory.hpp"
#include "arch/x86_64/common/Common.hpp"
#include "arch/x86_64/interrupts/IDT.hpp"
#include "drivers/input/Keyboard.hpp"
#include "input/input.hpp"
#include "kernel/log.hpp"
#include "uacpi/acpi.h"
#include "uacpi/resources.h"
#include "uacpi/tables.h"

namespace drivers::ps2 {
    input::key translate_e0(const u8 sc) {
        using input::key;
        switch (sc) {
            case 0x1C: return key::KP_ENTER;
            case 0x1D: return key::RCTRL;
            case 0x20: return key::MUTE;
            case 0x2E: return key::VOLUMEDOWN;
            case 0x30: return key::VOLUMEUP;
            case 0x35: return key::KP_SLASH;
            case 0x37: return key::SYSRQ;
            case 0x38: return key::RALT;
            case 0x47: return key::HOME;
            case 0x48: return key::UP;
            case 0x49: return key::PAGEUP;
            case 0x4B: return key::LEFT;
            case 0x4D: return key::RIGHT;
            case 0x4F: return key::END;
            case 0x50: return key::DOWN;
            case 0x51: return key::PAGEDOWN;
            case 0x52: return key::INSERT;
            case 0x53: return key::DELETE;
            case 0x5B: return key::LSUPER;
            case 0x5C: return key::RSUPER;
            case 0x5D: return key::MENU;
            case 0x5E: return key::POWER;
            default:
                return key::NONE;
        }
    }

    input::key translate_base(const u8 sc) {
        return sc <= 0x58 ? static_cast<input::key>(sc) : input::key::NONE;
    }

    void ps2_keyboard::set_leds(const u8 leds) {
        const u8 ps2_bits = ((leds & 0b100) ? 1 : 0)
                          | ((leds & 0b001) ? 2 : 0)
                          | ((leds & 0b010) ? 4 : 0);
        send_data_to_device(port, 0xED);
        send_data_to_device(port, ps2_bits);
    }

    void ps2_keyboard::on_byte(const u8 raw) {
        if (raw == 0xFA || raw == 0xFE)
            return;

        if (e1_remaining > 0) {
            if (--e1_remaining == 0) {
                report_key(input::key::PAUSE, true);
                report_key(input::key::PAUSE, false);
                sync();
            }
            return;
        }
        if (raw == 0xE1) {
            e1_remaining = 5;
            return;
        }

        if (raw == 0xE0) {
            e0 = true;
            return;
        }

        const bool pressed = (raw & 0x80) == 0;
        const u8 sc = raw & 0x7F;
        const input::key k = e0 ? translate_e0(sc) : translate_base(sc);
        e0 = false;

        if (k == input::key::NONE)
            return;
        report_key(k, pressed);
        sync();
    }

    ps2_keyboard* keyboard = nullptr;

    struct irq_context {
        u8 irq = 0;
        bool found = false;
    };

    uacpi_iteration_decision find_irq(void* ctx, uacpi_resource* res) {
        auto* irq_ctx = static_cast<irq_context*>(ctx);
        if (res->type == UACPI_RESOURCE_TYPE_IRQ) {
            irq_ctx->irq = res->irq.irqs[0];
            irq_ctx->found = true;
            return UACPI_ITERATION_DECISION_BREAK;
        }
        return UACPI_ITERATION_DECISION_CONTINUE;
    }

    i32 probe(uacpi_namespace_node* node, uacpi_namespace_node_info* info) {
        log::info("[ PS2 ] Starting to probe PS2...");
        x64::set_INT_flag(false);

        uacpi_resources *kb_res;
        auto table = acpi::acpi::acpi::find_table(ACPI_FADT_SIGNATURE);
        auto* fadt = static_cast<acpi_fadt*>(table.ptr);
        if (fadt == nullptr) {
            x64::set_INT_flag(true);
            return -ENODEV;
        }

        const uacpi_status st = uacpi_get_current_resources(node, &kb_res);
        if (uacpi_unlikely_error(st)) {
            log::error("[ PS2 ] Unable to retrieve PS2 keyboard resources: %s", uacpi_status_to_string(st));
            x64::set_INT_flag(true);
            return -ENODEV;
        }

        // check if ps2 controller exists
        if ((fadt->iapc_boot_arch & 0x2) == false) // 8042 flag
        {
            x64::set_INT_flag(true);
            return -ENODEV;
        }

        // disable devices
        log::info("[ PS2 ] Disabling ports...");
        x64::outb(INPUT_PORT, 0xAD);
        wait_for_command_completion();
        x64::outb(INPUT_PORT, 0xA7);
        wait_for_command_completion();

        log::info("[ PS2 ] Flushing buffers...");
        flush_buffers(); // Flush

        // do config stuf
        log::info("[ PS2 ] Configuring...");
        auto config = read_config();
        config.first_port_interrupt = false;
        config.second_port_interrupt = false;
        config.first_port_translation = false;
        config.first_port_clock = true;
        write_config(config);
        flush_buffers(); // Flush

        // self test
        log::info("[ PS2 ] Performing self-test...");
        const auto saved_config = read_config();
        x64::outb(INPUT_PORT, 0xAA);
        wait_for_command_completion();
        wait_for_read();
        auto self_test = x64::inb(OUTPUT_PORT);
        if (self_test != 0x55) {
            log::error("[ PS2 ] Failed to perform self test: %x", self_test);
            x64::set_INT_flag(true);
            return -ENODEV;
        }
        write_config(saved_config);
        flush_buffers(); // Flush

        // check port count (1 or 2 bc like its hardcoded max 2 smh old hardware bad)
        bool dual_channel = false;
        x64::outb(INPUT_PORT, 0xA8);
        wait_for_command_completion();
        config = read_config();
        if (config.second_port_clock == false) {
            dual_channel = true;
            x64::outb(INPUT_PORT, 0xA7);
            wait_for_command_completion();
            config.second_port_interrupt = false;
            config.second_port_clock = true;
            write_config(config);
        }
        flush_buffers(); // Flush

        // reenable
        log::info("[ PS2 ] Enabling ports...");
        auto final_config = read_config();
        x64::outb(INPUT_PORT, 0xAE);
        wait_for_command_completion();
        final_config.first_port_interrupt = true;
        final_config.first_port_clock = false;
        if (dual_channel) {
            x64::outb(INPUT_PORT, 0xA8);
            wait_for_command_completion();
            final_config.second_port_interrupt = true;
            final_config.second_port_clock = false;
        }
        write_config(final_config);
        flush_buffers(); // Flush

        // reset
        log::info("[ PS2 ] Resetting devices...");
        reset_device(1);
        flush_buffers(); // Flush

        // Disable scanning
        send_data_to_device(1, 0xF5);
        if (!wait_for_ack())
            log::warn("[ PS2 ] Failed to disable PS2 scanning!");

        // Identify
        send_data_to_device(1, 0xF2);
        if (!wait_for_ack())
            log::warn("[ PS2 ] Identify ACK unexpected");

        // id1 id2
        wait_for_read();
        auto id1 = x64::inb(OUTPUT_PORT);
        uint8_t id2 = 0x0;
        if (id1 == 0xAB) {
            wait_for_read();
            id2 = x64::inb(OUTPUT_PORT);
        }

        // Enable Scanning
        flush_buffers(); // Flush
        send_data_to_device(1, 0xF4);
        if (!wait_for_ack())
            log::warn("[ PS2 ] Enable scanning ACK unexpected");

        // idk
        send_data_to_device(1, 0xF0);
        if (!wait_for_ack())
            log::warn("[ PS2 ] Something wrong '164'");

        // Set scancode
        send_data_to_device(1, 1);
        if (!wait_for_ack())
            log::warn("[ PS2 ] Set scancode ACK unexpected");

        // Install IRQ
        if (id1 == 0xAB) {
            log::info("[ PS2 ] Keyboard on port 1");
            keyboard = input::create_device<ps2_keyboard>(1);

            irq_context ctx;
            uacpi_for_each_resource(kb_res, find_irq, &ctx);

            if (ctx.found) {
                IDT::Install_handler(keyboard_interrupt, ctx.irq);
            } else {
                log::warn("[ PS2 ] No IRQ found in resources, defaulting to IRQ 1");
                IDT::Install_handler(keyboard_interrupt, 1);
            }
        } else if (id1 == 0x00 || id1 == 0x03 || id1 == 0x04) {
            log::info("[ PS2 ] Mouse on port 1");
        } else {
            log::warn("[ PS2 ] Unknown device %x, %x on port 1", id1, id2);
        }
        log::info("%x %x", id1, id2);
        if (dual_channel) {
            reset_device(2);
        }

        uacpi_free_resources(kb_res);
        x64::set_INT_flag(true);
        log::info("[ PS2 ] Flushing buffers...");
        flush_buffers(); // Flush
        return UACPI_STATUS_OK;
    }

    void init(acpi::acpi& acpi) {
        acpi.register_driver({
            .device_name = "PS2 Keyboard",
            .pnp_ids = ps2k_pnp_ids,
            .device_probe = probe,
        });
    }

    status_register read_status() {
        status_register status {};
        const auto raw = x64::inb(INPUT_PORT);
        memcpy(&status, &raw, sizeof(status));
        return status;
    }

    config_register read_config() {
        x64::outb(INPUT_PORT, 0x20);
        wait_for_read();
        config_register config = {};
        const auto raw = x64::inb(OUTPUT_PORT);
        memcpy(&config, &raw, sizeof(config));
        return config;
    }

    void write_config(config_register config) {
        u8 config_bits = 0;
        memmove(&config_bits, &config, sizeof(config));
        x64::outb(INPUT_PORT, 0x60);
        x64::outb(DATA_PORT, config_bits);
        wait_for_command_completion();
    }

    void wait_for_command_completion() {
        for (int i = 0; i < 1000000; ++i) {
            if (read_status().input_buffer_status == false)
                return;
        }
        log::warn("[ PS2 ] Command timed out! This time out is probably maybe fine?");
    }

    void wait_for_read() {
        for (int i = 0; i < 10000000; ++i) {
            if (read_status().output_buffer_status == true)
                return;
        }
        log::warn("[ PS2 ] Command timed out!");
    }

    bool wait_for_ack(const int max_polls) {
        for (int i = 0; i < max_polls; i++) {
            if (read_status().output_buffer_status) {
                uint8_t b = x64::inb(OUTPUT_PORT);
                if (b == 0xFA) return true;
                if (b == 0xFE) return false; // resend
            }
        }
        return false;
    }

    void flush_buffers() {
        while (read_status().output_buffer_status == true)
            x64::inb(OUTPUT_PORT);
    }

    void send_data_to_device(const i8 device, const u8 data) {
        if (device == 1) {
            wait_for_command_completion();
            x64::outb(DATA_PORT, data);
            wait_for_command_completion();
        }
        else if (device == 2) {
            x64::outb(INPUT_PORT, 0xD4);
            wait_for_command_completion();
            x64::outb(DATA_PORT, data);
            wait_for_command_completion();
        }
    }

    bool reset_device(i8 device) {
        send_data_to_device(device, 0xFF);
        wait_for_read();
        const auto byte1 = x64::inb(OUTPUT_PORT);
        wait_for_read();
        const auto byte2 = x64::inb(OUTPUT_PORT);
        const auto bat = (byte1 == 0xFA) ? byte2 : byte1;
        if (bat == 0xFC) {
            log::warn("[ PS2 ] Device on port %d failed to reset!", device);
            return false;
        }

        return true;
    }

    void keyboard_interrupt(const IDT::ISR_Registers* regs) {
        auto st = x64::inb(0x64);
        if (!(st & 1))
            return;
        const u8 raw = x64::inb(OUTPUT_PORT);

        if (keyboard)
            keyboard->on_byte(raw);
    }
}
