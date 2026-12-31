#include "PCI.hpp"

#include "std/printf.hpp"

#include "std/types.hpp"
#include "arch/x86_64/common/Common.hpp"
#include "kernel/log.hpp"
#include "arch/x86_64/interrupts/IDT.hpp"

namespace PCI {
    uint64_t get_msi_offset(PCI_Device device) {
        int safety = 32;
        uint8_t cap_ptr = pci_read8(device.bus, device.device, device.function, 0x34);

        while (cap_ptr != 0 && safety--) {
            uint8_t id = pci_read8(device.bus, device.device, device.function, cap_ptr);
            uint8_t next = pci_read8(device.bus, device.device, device.function, cap_ptr+1);

            if (id == 0x05) {
                return cap_ptr;
            }

            cap_ptr = next;
        }
        return 0;
    }

    void install_interrupt(const PCI_Device &dev, const IDT::isr_t handler, uint8_t irq) {
        uint64_t msi_offset = get_msi_offset(dev);

        if (msi_offset != 0) {
            // MSI

            // Disable MSI
            uint16_t control = pci_read16(dev.bus, dev.device, dev.function, msi_offset + 0x02);
            control &= ~1;
            pci_write16(dev.bus, dev.device, dev.function, msi_offset + 0x02, control);

            const uint8_t vector = irq+32;
            const uint16_t data = vector;
            const uint32_t addr = x64::rdmsr(0x1B) & 0xFFFFF000;

            // Use 1 vector
            control &= ~(0b111 << 4);

            pci_write32(dev.bus, dev.device, dev.function, msi_offset + 0x04, addr);

            if (control & (1 << 7)) { // 64-bit
                pci_write32(dev.bus, dev.device, dev.function, msi_offset + 0x08, 0x0);
                pci_write16(dev.bus, dev.device, dev.function, msi_offset + 0x0C, data);
            } else { // 32bit
                pci_write16(dev.bus, dev.device, dev.function, msi_offset + 0x08, data);
            }

            // Disable INTX
            uint16_t cmd = PCI::pci_read16(dev.bus, dev.device, dev.function, 0x04);
            cmd |= (1 << 10);
            pci_write16(dev.bus, dev.device, dev.function, 0x04, cmd);

            IDT::Install_handler(handler, irq);

            // Enable MSI
            control |= 1;
            pci_write16(dev.bus, dev.device, dev.function, msi_offset + 0x02, control);
            log::info("[ PCI ] Installed MSI interrupt");
        } else {
            irq = pci_read8(dev.bus, dev.device, dev.function, 0x3C);
            IDT::Install_handler(handler, irq);
            log::info("[ PCI ] Installed INTX interrupt");
        }
    }


    uint32_t pci_read32(const uint8_t bus, const uint8_t device, const uint8_t func, const uint8_t offset) {
        const uint32_t address = (1u << 31) |
        (static_cast<uint32_t>(bus) << 16) |
        (static_cast<uint32_t>(device) << 11) |
        (static_cast<uint32_t>(func) << 8) |
        (offset & 0xFC);
        x64::outl(0xCF8, address);
        return x64::inl(0xCFC);
    }

    uint16_t pci_read16(const uint8_t bus, const uint8_t device, const uint8_t func, const uint8_t offset) {
        const uint32_t val = pci_read32(bus, device, func, offset);
        return (val >> ((offset & 2) * 8)) & 0xFFFF;
    }

    uint8_t pci_read8(const uint8_t bus, const uint8_t device, const uint8_t func, const uint8_t offset) {
        const uint32_t val = pci_read32(bus, device, func, offset);
        return (val >> ((offset & 3) * 8)) & 0xFF;
    }

    void pci_write32(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset, u32 value) {
        const uint32_t address = (1u << 31) |
        (static_cast<uint32_t>(bus) << 16) |
        (static_cast<uint32_t>(device) << 11) |
        (static_cast<uint32_t>(func) << 8) |
        (offset & 0xFC);
        x64::outl(0xCF8, address);
        x64::outl(0xCFC, value);
    }

    void pci_write16(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset, u16 value) {
        u32 current = pci_read32(bus, device, func, offset & 0xFC);
        u8 shift = (offset & 2) * 8;
        current &= ~(0xFFFFu << shift);
        current |= (static_cast<u32>(value) << shift);
        pci_write32(bus, device, func, offset & 0xFC, current);
    }

    void pci_write8(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset, u8 value) {
        u32 current = pci_read32(bus, device, func, offset & 0xFC);
        u8 shift = (offset & 3) * 8;
        current &= ~(0xFFu << shift);
        current |= (static_cast<u32>(value) << shift);
        pci_write32(bus, device, func, offset & 0xFC, current);
    }

    void Test() {
        uint32_t devices = 0;
        for (int bus = 0; bus < 256; bus++) {
            for (int dev = 0; dev < 32; dev++) {
                for (int func = 0; func < 8; func++) {

                    const uint16_t vendor = pci_read16(bus, dev, func, 0x00);

                    if (vendor == 0xFFFF || vendor == 0000)
                        continue;

                    const uint16_t device = pci_read16(bus, dev, func, 0x02);

                    std::kernel::printf("&fVendor: &a%x&f, Device: &a%x, Fun: &a%x ", vendor, device, func);
                    switch (vendor) {
                        case 0x8086: {
                            std::kernel::printf("&bIntel ");
                            switch (device) {
                                case 0x5914: {
                                    std::kernel::printf("&7Xeon E3-1200 Host Bridge");
                                    break;
                                }
                                case 0x5917: {
                                    std::kernel::printf("&7UHD Graphics 620");
                                    break;
                                }
                                case 0x9D4E: {
                                    std::kernel::printf("&7100 Series Chipset Family");
                                    break;
                                }
                                case 0x1237: {
                                    std::kernel::printf("&7440FX - 82441FX PMC");
                                    break;
                                }
                                case 0x7000: {
                                    std::kernel::printf("&782371SB PIIX3 ISA");
                                    break;
                                }
                                case 0x100E: {
                                    std::kernel::printf("&7Gigabit Ethernet Controller");
                                    break;
                                }
                            }
                            break;
                        }
                        case 0x10DE: {
                            std::kernel::printf("&aNvidia ");
                            if (device == 0x1d10)
                                std::kernel::printf("&7GeForce MX150");
                            break;
                        }
                        case 0x10EC: {
                            std::kernel::printf("&9Realtek ");
                            if (device == 0x5287)
                                std::kernel::printf("&7RTL8411B PCI Express Card Reader");
                            break;
                        }
                        case 0x168C: {
                            std::kernel::printf("&dAtheros ");
                            if (device == 0x003e)
                                std::kernel::printf("&7Wireless Network Adapter");
                            break;
                        }
                        case 0x1AF4:
                        case 0x1B36:
                        case 0x1234: {
                            std::kernel::printf("&eQEMU ");
                            if (device == 0x1052)
                                std::kernel::printf("&7Virtio input");
                            if (device == 0x1111)
                                std::kernel::printf("&7Bochs Graphics Adapter");
                            if (device == 0xD)
                                std::kernel::printf("&7XHCI Host Controller");
                            break;
                        }
                        default: std::kernel::printf("&cUnknown");
                    }
                    std::kernel::printf("\n");
                    devices++;
                }
            }
        }
        std::kernel::printf("&ffound &a%u &fPCI Devices\n", devices);
    }

    PCI_Device Find(const uint32_t vendor, const uint32_t device_) {
        for (int bus = 0; bus < 256; bus++) {
            for (int dev = 0; dev < 32; dev++) {
                for (int fn = 0; fn < 8; fn++) {
                    const uint16_t vid = pci_read16(bus, dev, fn, 0x00);
                    const uint16_t did = pci_read16(bus, dev, fn, 0x02);
                    if (vid == vendor && did == device_) {
                        PCI_Device device{};
                        device.bus = bus; device.device = dev; device.function = fn;
                        device.vendor_id = vid; device.device_id = did;
                        for (int i = 0; i < 6; ++i) {
                            device.bar[i] = pci_read32(bus, dev, fn, 0x10 + i*4);
                        }
                        return device;
                    }
                }
            }
        }
        constexpr PCI_Device none = {};
        return none;
    }

    uint32_t get_class(const uint8_t bus, const uint8_t dev, const uint8_t fn) {
        const uint8_t base = pci_read8(bus, dev, fn, 0x0B);
        const uint8_t sub  = pci_read8(bus, dev, fn, 0x0A);
        const uint8_t ifc  = pci_read8(bus, dev, fn, 0x09);

        return (ifc << 16) | (sub << 8) | base;
    }

    PCI_Device Find_Class(const uint32_t Class) {
        for (int bus = 0; bus < 256; bus++) {
            for (int dev = 0; dev < 32; dev++) {
                uint16_t vid = pci_read16(bus, dev, 0, 0x00);
                if (vid == 0xFFFF) continue;
                const uint8_t header = pci_read8(bus, dev, 0, 0x0E);
                const int fn_limit = (header & 0x80) ? 8 : 1;

                for (int fn = 0; fn < fn_limit; fn++) {
                    vid = pci_read16(bus, dev, fn, 0x00);
                    if (vid == 0xFFFF || vid == 0x0000) continue;
                    uint32_t test = get_class(bus, dev, fn);
                    if (test == Class) {
                        PCI_Device device{};
                        device.bus = bus;
                        device.device = dev;
                        device.function = fn;
                        device.vendor_id = vid;
                        device.device_id = pci_read16(bus, dev, fn, 0x02);

                        for (int i = 0; i < 6; ++i) {
                            device.bar[i] =
                                pci_read32(bus, dev, fn, 0x10 + i * 4);
                        }
                        return device;
                    }
                }
            }
        }
        return {};
    }

    PCI_Device find_vendor_class(uint32_t vendor, uint8_t base_class, uint8_t sub_class) {
        for (int bus = 0; bus < 256; bus++) {
            for (int dev = 0; dev < 32; dev++) {
                uint16_t vid = pci_read16(bus, dev, 0, 0x00);
                if (vid == 0xFFFF) continue;
                const uint8_t header = pci_read8(bus, dev, 0, 0x0E);
                const int fn_limit = (header & 0x80) ? 8 : 1;

                for (int fn = 0; fn < fn_limit; fn++) {
                    vid = pci_read16(bus, dev, fn, 0x00);
                    if (vid == 0xFFFF || vid == 0x0000) continue;

                    const uint8_t base = pci_read8(bus, dev, fn, 0x0B);
                    const uint8_t sub  = pci_read8(bus, dev, fn, 0x0A);

                    if (base == base_class && sub == sub_class && vendor == vid) {
                        PCI_Device device{};
                        device.bus = bus;
                        device.device = dev;
                        device.function = fn;
                        device.vendor_id = vid;
                        device.device_id = pci_read16(bus, dev, fn, 0x02);
                        for (int i = 0; i < 6; ++i)
                            device.bar[i] = pci_read32(bus, dev, fn, 0x10 + i * 4);
                        return device;
                    }
                }
            }
        }
        return {};
    }

    PCI_Device find_class_with_sub(const u8 base_class, const u8 sub_class) {
        for (int bus = 0; bus < 256; bus++) {
            for (int dev = 0; dev < 32; dev++) {
                uint16_t vid = pci_read16(bus, dev, 0, 0x00);
                if (vid == 0xFFFF) continue;
                const uint8_t header = pci_read8(bus, dev, 0, 0x0E);
                const int fn_limit = (header & 0x80) ? 8 : 1;

                for (int fn = 0; fn < fn_limit; fn++) {
                    vid = pci_read16(bus, dev, fn, 0x00);
                    if (vid == 0xFFFF || vid == 0x0000) continue;

                    const uint8_t base = pci_read8(bus, dev, fn, 0x0B);
                    const uint8_t sub  = pci_read8(bus, dev, fn, 0x0A);

                    if (base == base_class && sub == sub_class) {
                        PCI_Device device{};
                        device.bus = bus;
                        device.device = dev;
                        device.function = fn;
                        device.vendor_id = vid;
                        device.device_id = pci_read16(bus, dev, fn, 0x02);
                        for (int i = 0; i < 6; ++i)
                            device.bar[i] = pci_read32(bus, dev, fn, 0x10 + i * 4);
                        return device;
                    }
                }
            }
        }
        return {};
    }
}
