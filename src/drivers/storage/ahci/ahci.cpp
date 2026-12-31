#include "ahci.hpp"

#include "ahci_device.hpp"
#include "ahci_helper.hpp"
#include "drivers/bus/pci/PCI.hpp"
#include "kernel/memory/Paging.hpp"
#include "std/printf.hpp"
#include "arch/x86_64/common/Common.hpp"
#include "kernel/log.hpp"
#include "kernel/time/Sleep.hpp"
#include "kernel/system.hpp"

drivers::ahci::ahci::ahci() {

}

drivers::ahci::ahci::~ahci() {

}

void drivers::ahci::ahci::init() {
    if (hba != nullptr) {
        log::warn("ACHI was already initialized.");
        return;
    }

    const auto device = PCI::find_class_with_sub(0x01, 0x06);
    //const u8 irq = PCI::pci_read8(device.bus, device.device, device.function, 0x3C);

    u16 cmd = device.read16(0x04);
    cmd |= (1 << 1) | (1 << 2);   // memory space, bus master
    cmd &= ~(1 << 10);            // interrupt disable off
    device.write16(0x04, cmd);

    constexpr uint8_t irq = 11;
    PCI::install_interrupt(device, [](const IDT::ISR_Registers* regs) {
        const auto ahci = &systemPL::ahci;
        ahci->on_interrupt(regs);
    }, irq);

    hba = reinterpret_cast<volatile hba_memory*>(static_cast<u64>(device.bar[5] & 0xFFFFFFF0));
    Paging::MapMemory(&Paging::kernel_space, reinterpret_cast<u64>(hba), reinterpret_cast<u64>(hba), reinterpret_cast<u64>(hba) + sizeof(hba_memory), Paging::Profile::MMIO);

    //if (hba->cap2 & 1) {
    //    hba->bohc |= (1 << 1);
    //    while ((hba->bohc & 1) != 0) {
    //        Time::Sleep(10);
    //    }
    //    if (hba->bohc & (1 << 4))
    //        Time::Sleep(2000);
    //}

    hba->ghc.ahci_enable = true;
    while (!hba->ghc.ahci_enable) {}
    probe_ports();
    hba->ghc.interrupts_enabled = true;
    while (!hba->ghc.interrupts_enabled) {}

    Time::Sleep(100);
}

drivers::ahci::ahci_device *drivers::ahci::ahci::request_device(const u32 id) {
    if (id >= 32) {
        log::warn("Attempted to request non existant device!");
        return new ahci_device(nullptr, false);
    }
    return new ahci_device(&ports[id], ports[id].is_active());
}

void drivers::ahci::ahci::on_interrupt(const IDT::ISR_Registers* isr) {
    const u32 global_is = hba->is;
    if (!global_is)
        return;

    for (int i = 0; i < 32; ++i) {
        if ((global_is & (1u << i)) && ports[i].is_active())
            ports[i].on_interrupt();
    }
    hba->is = global_is;
}

void drivers::ahci::ahci::probe_ports() {
    const u32 ports_implemented = hba->pi;
    for (int i = 0; i < 32; ++i) {
        if (ports_implemented & (1 << i)) {
            auto port_type = get_port_type(&hba->ports[i]);
            if (port_type == port_type::sata || port_type == port_type::satapi)
                ports[i].configure(port_type, &hba->ports[i], i, hba);
        }
    }
}
