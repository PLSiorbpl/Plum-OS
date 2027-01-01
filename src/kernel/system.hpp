#pragma once
#include "drivers/acpi/acpi.hpp"
#include "arch/x86_64/interrupts/APIC.hpp"
#include "drivers/storage/ahci/ahci.hpp"
#include "fs/fat32/fat32.hpp"
#include "fs/ext2/ext2.hpp"
#include "fs/partition/partition_manager.hpp"
#include "drivers/video/framebuffer.hpp"
#include "std/types.hpp"
#include "tty/console.hpp"
#include "tty/tty.hpp"

struct Framebuffer;

namespace systemPL {
    extern "C" u64 kernel_rsp;

    extern "C" void enter_user_space();

    extern "C" void handle_syscall();

    extern drivers::ahci::ahci ahci;
    extern framebuffer::framebuffer fb;
    extern fs::partition::partition_manager partition_manager;
    extern drivers::ahci::ahci_device *_device;
    extern fs::FAT32::fat32_manager fat_manager;
    extern drivers::acpi::acpi acpi;
    extern apic::IOAPIC ioapic;
    extern fs::ext2::Ext2 ext2;
    extern console screen;
    extern tty::line_discipline console_tty;

    void Init(framebuffer::framebuffer_info framebuffer_info);
}
