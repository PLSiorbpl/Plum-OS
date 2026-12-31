# Bootable images. All outputs go to the build directory.

set(LIMINE    ${CMAKE_SOURCE_DIR}/vendor/limine)
set(BOOT_IMG  ${CMAKE_BINARY_DIR}/boot.img)
set(ISO_IMG   ${CMAKE_BINARY_DIR}/PlumOS.iso)
set(ISO_DIR   ${CMAKE_BINARY_DIR}/iso_dir)
set(KERNEL_ELF $<TARGET_FILE:Kernel>)

# ---------------------------------------------------------
# build: 64 MiB FAT boot image with limine + kernel

add_custom_target(build
        COMMENT "Building boot image"
        COMMAND dd if=/dev/zero of=${BOOT_IMG} bs=1M count=64 status=none
        COMMAND mformat -i ${BOOT_IMG} -h 32 -t 32 -n 64 -F ::

        COMMAND mmd -i ${BOOT_IMG} ::/EFI ::/EFI/BOOT ::/boot ::/boot/limine

        COMMAND mcopy -i ${BOOT_IMG} ${LIMINE}/BOOTX64.EFI         ::/EFI/BOOT/BOOTX64.EFI
        COMMAND mcopy -i ${BOOT_IMG} ${LIMINE}/limine-uefi-cd.bin  ::/boot/limine/limine-uefi-cd.bin
        COMMAND mcopy -i ${BOOT_IMG} ${LIMINE}/limine-bios-cd.bin  ::/boot/limine/limine-bios-cd.bin
        COMMAND mcopy -i ${BOOT_IMG} ${LIMINE}/limine-bios.sys     ::/boot/limine/limine-bios.sys
        COMMAND mcopy -i ${BOOT_IMG} ${BOOT_DIR}/limine.conf       ::/boot/limine/limine.conf
        COMMAND mcopy -i ${BOOT_IMG} ${KERNEL_ELF}                 ::/Kernel.elf
        DEPENDS Kernel
        VERBATIM
)

# ---------------------------------------------------------
# iso: hybrid BIOS/UEFI ISO

add_custom_target(iso
        COMMENT "Building ISO image"
        COMMAND rm -rf ${ISO_DIR}
        COMMAND mkdir -p ${ISO_DIR}/boot/limine ${ISO_DIR}/EFI/BOOT

        COMMAND cp ${LIMINE}/BOOTX64.EFI         ${ISO_DIR}/EFI/BOOT/BOOTX64.EFI
        COMMAND cp ${LIMINE}/limine-uefi-cd.bin  ${ISO_DIR}/boot/limine/
        COMMAND cp ${LIMINE}/limine-bios-cd.bin  ${ISO_DIR}/boot/limine/
        COMMAND cp ${LIMINE}/limine-bios.sys     ${ISO_DIR}/boot/limine/
        COMMAND cp ${BOOT_DIR}/limine.conf       ${ISO_DIR}/boot/limine/
        COMMAND cp ${KERNEL_ELF}                 ${ISO_DIR}/Kernel.elf

        COMMAND xorriso -as mkisofs
            -b boot/limine/limine-bios-cd.bin
            -no-emul-boot -boot-load-size 4 -boot-info-table
            --efi-boot boot/limine/limine-uefi-cd.bin
            -efi-boot-part --efi-boot-image
            --protective-msdos-label
            ${ISO_DIR} -o ${ISO_IMG}
        COMMAND ${LIMINE}/limine bios-install ${ISO_IMG}
        DEPENDS Kernel
        VERBATIM
)
