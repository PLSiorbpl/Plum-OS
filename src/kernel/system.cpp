#include "system.hpp"

#include "drivers/acpi/acpi.hpp"
#include "kernel/process/FileDescriptor.hpp"
#include "limine.h"
#include "linker_info.hpp"
#include "log.hpp"
#include "kernel/memory/heap.hpp"
#include "arch/x86_64/interrupts/IDT.hpp"
#include "kernel/memory/Paging.hpp"
#include "arch/x86_64/gdt/gdt.hpp"
#include "drivers/storage/ahci/ahci.hpp"
#include "drivers/storage/ahci/ahci_device.hpp"
#include "fs/partition/partition_manager.hpp"
#include "drivers/video/framebuffer.hpp"
#include "drivers/input/ps2/ps2.hpp"
#include "drivers/usb/xhci/xHCI.hpp"
#include "kernel/memory/mem_helper.hpp"
#include "arch/x86_64/interrupts/APIC.hpp"
#include "arch/x86_64/interrupts/lapic.hpp"
#include "fs/devicefs/DeviceFilesystem.hpp"
#include "drivers/net/nic/RTL8139.hpp"
#include "drivers/hpet/hpet.hpp"
#include "uacpi/uacpi.h"
#include "fs/fat32/fat32.hpp"
#include "kernel/process/Process_manager.hpp"
#include "memory/PMM.hpp"
#include "userspace/shell.hpp"

extern u64 kernel_address_vert;
extern u64 kernel_address_phys;
extern volatile limine_memmap_request memmap_request;

namespace systemPL {
    drivers::ahci::ahci ahci;
    framebuffer::framebuffer fb;
    fs::partition::partition_manager partition_manager;
    drivers::ahci::ahci_device *_device;
    fs::FAT32::fat32_manager fat_manager;
    drivers::acpi::acpi acpi;
    apic::IOAPIC ioapic;
    fs::ext2::Ext2 ext2;

    console screen { fb };
    tty::line_discipline console_tty { screen };

    void Init(framebuffer::framebuffer_info framebuffer_info) {
        init_tss();

        // Page memory manager
        PMM::initialize(memmap_request.response);
        const u64 kernel_size = reinterpret_cast<u64>(&Linker::__kernel_end) - reinterpret_cast<u64>(&Linker::__kernel_start);
        PMM::reserve(kernel_address_phys, kernel_size);

        // Initialize Paging
        Paging::Init();
        Paging::MapMemory(&Paging::kernel_space, kernel_address_vert, kernel_address_phys, kernel_size, Paging::Profile::UserCode | Paging::Writable);

        // Map HHDM
        for (u64 i = 0; i < memmap_request.response->entry_count; i++) {
            const auto* entry = memmap_request.response->entries[i];
            switch (entry->type) {
                case LIMINE_MEMMAP_USABLE:
                case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE:
                case LIMINE_MEMMAP_ACPI_RECLAIMABLE:
                case LIMINE_MEMMAP_ACPI_NVS:
                //case LIMINE_MEMMAP_FRAMEBUFFER:
                    Paging::MapMemory(&Paging::kernel_space, hhdm_offset + entry->base, entry->base, entry->length, Paging::Profile::UserData);
                    break;
                default:
                    break;
            }
        }

        Paging::ActivateAddressSpace(&Paging::kernel_space);

        // Heap Initialization
        heap::heap_init(1024*1024*256);

        fb.init(framebuffer_info);
        screen.init();

        log::info("IDT:\n"); fb.swap();
        IDT::IDT_Install();

        log::info("uACPI:\n"); fb.swap();
        uint8_t acpi_early_buf[4096];
        uacpi_setup_early_table_access(acpi_early_buf, sizeof(acpi_early_buf));
        log::info("ioAPIC:\n");
        ioapic.init();
        log::info("ACPI (may take a while):\n"); fb.swap();
        acpi.init();

        log::info("HPET:\n"); fb.swap();

        hpet::init();
        lapic::calibrate_lapic_timer();

        log::info("RTL:\n"); fb.swap();
        RTL8139::driver.Init();

        log::info("PS2:\n"); fb.swap();
        drivers::ps2::init(acpi);
        acpi.enumerate_bus();

        log::info("aHCI:\n");;
        log::info("FAT32:\n"); fb.swap();

        ahci.init();
        for (int i = 0; i < 32; ++i) {
            auto device = ahci.request_device(i);
            if (!device->is_active())
                continue;

            device->initialize();

            if (i == 0) {
                ext2.init(*device);
                ext2.mount("/ext2");
            }
            fat_manager.init(*device);
        }
        fat_manager.mount();


        auto* hello = vfs::vfs.open("/ext2/home/user/document.txt", 0);
        auto* e = static_cast<char*>(heap::malloc_align(hello->size() + 1, 0x1000));
        auto n = hello->read(e, hello->size());
        e[n > 0 ? n : 0] = '\0';
        log::warn("hello: %s", e);

        heap::free_align(e);
        delete hello;

        fs::DeviceFileSystem devfs;
        fs::stdoutObject stdout_device;
        fs::stdinObject stdin_object;
        fs::input_kbd input_kbd_object;

        devfs.register_device("stdout", &stdout_device);
        devfs.register_device("stdin", &stdin_object);
        devfs.register_device("input/kbd", &input_kbd_object);
        vfs::vfs.mount("/dev", &devfs);

        log::info("xHCI:\n"); fb.swap();

        USB::m_xhci_driver.init_device();
        USB::m_xhci_driver.start_device();

        fb.swap();

        enter_user_space(); // set up syscalls calling and STAR ...
        vfs::create_thread(nullptr, 0);
        vfs::create_thread(user_space_main, 3);
        vfs::enter_ring3(vfs::Threads[0]);
    }
}
