#pragma once
#include "std/types.hpp"
#include "input/input.hpp"

namespace USB {
    class xhci_device;

    struct hid_boot_report {
        u8 modifiers;
        u8 reserved;
        u8 keys[6];
    };

    class usb_keyboard final : public input::device {
    public:
        usb_keyboard(const xhci_device* dev, const u8 interface_num)
            : device("USB Keyboard"), m_dev(dev), m_interface(interface_num) {}

        void on_report(const u8* report);
        void release_all();

    private:
        const xhci_device* m_dev;
        u8 m_interface;
        hid_boot_report m_prev {};
    };
}
