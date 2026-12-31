# QEMU run target. Expects BOOT_IMG from image.cmake.

set(DISK_IMG ${CMAKE_BINARY_DIR}/disk.img)   # GPT disk: FAT32 + ext2 (scripts/Make_disk.sh)
set(OVMF     ${BOOT_DIR}/ovmf_code_4M.fd)
set(QEMU_LOG ${CMAKE_BINARY_DIR}/qemu.log)

set(QEMU_FLAGS
        # ----- PC -----
        -cpu max
        -m 1G
        -M q35
        -vga std
        -boot order=c
        -display gtk
        # ----- Firmware / boot drive -----
        -drive if=pflash,format=raw,readonly=on,file=${OVMF}
        -drive if=none,id=boot,format=raw,file=${BOOT_IMG}
        -device virtio-blk-pci,drive=boot
        # ----- AHCI -----
        -device ahci,id=ahci
        -device ide-hd,drive=hd0,bus=ahci.0
        -drive file=${DISK_IMG},format=raw,if=none,id=hd0
        # ----- NVME -----
        #-device nvme,drive=NVME1,serial=nvme-1
        #-drive file=${DISK_IMG},format=raw,if=none,id=NVME1
        # ----- USB -----
        -device qemu-xhci,id=xhci
        #-device usb-tablet
        -device usb-mouse
        -device usb-kbd
        #-device usb-storage,bus=xhci.0,drive=pendrive,removable=on
        #-drive id=pendrive,file=${USB_IMG},format=raw,if=none
        #-device virtio-keyboard-pci
        # ----- NET -----
        -netdev tap,id=n0,ifname=tap0,script=no,downscript=no
        -device rtl8139,netdev=n0
        # ----- Debug -----
        -serial stdio
        -no-reboot
        -d int,cpu_reset
        -D ${QEMU_LOG}
        #-d trace:usb_xhci_*
        #-d usb,guest_errors,int
        #-s
)

add_custom_target(run
        COMMENT "Launching QEMU"
        COMMAND bash -c
            "[ -f '${DISK_IMG}' ] || sudo bash '${CMAKE_SOURCE_DIR}/scripts/Make_disk.sh' '${DISK_IMG}'"
        COMMAND bash -c
            "[ \"$(cat /sys/class/net/tap0/owner 2>/dev/null)\" = \"$(id -u)\" ] || bash '${CMAKE_SOURCE_DIR}/scripts/setup-TAP.sh'"
        COMMAND qemu-system-x86_64 ${QEMU_FLAGS}
        DEPENDS build
        VERBATIM
)
