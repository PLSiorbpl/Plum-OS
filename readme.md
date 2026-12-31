# Plum-OS
[![Stars](https://img.shields.io/github/stars/PLSiorbpl/PLum-OS?style=for-the-badge&logo=github)](https://github.com/PLSiorbpl/PLum-OS/stargazers)
[![Forks](https://img.shields.io/github/forks/PLSiorbpl/PLum-OS?style=for-the-badge&logo=github)](https://github.com/PLSiorbpl/PLum-OS/network/members)
[![Issues](https://img.shields.io/github/issues/PLSiorbpl/PLum-OS?style=for-the-badge&logo=github)](https://github.com/PLSiorbpl/PLum-OS/issues)
[![License](https://img.shields.io/github/license/PLSiorbpl/PLum-OS?style=for-the-badge)](https://github.com/PLSiorbpl/PLum-OS/blob/main/LICENSE)
[![Last Commit](https://img.shields.io/github/last-commit/PLSiorbpl/PLum-OS?style=for-the-badge)](https://github.com/PLSiorbpl/PLum-OS/commits)
[![Downloads](https://img.shields.io/github/downloads/PLSiorbpl/PLum-OS/total?style=for-the-badge&logo=github)](https://github.com/PLSiorbpl/PLum-OS/releases)   

![](docs/screenshots/Screen1.png)
- Very basic 64bit UEFI kernel made by PLSiorbpl and Imated in **C++**
- _**Should**_ work on all modern and older Computers supporting UEFI
- Boots in **UEFI** **(be careful on real machine)**

## Structure
```bash
Plum-OS/
├── CMakeLists.txt      # Kernel target
├── cmake/              # image.cmake (build, iso), qemu.cmake (run)
├── boot/               # limine.conf, linker.ld, OVMF firmware
├── scripts/            # build.sh, install.sh, Make_disk.sh, setup-TAP.sh
├── docs/screenshots/
├── vendor/             # limine, uACPI (submodules)
└── src/
    ├── arch/x86_64/    # boot, interrupts, gdt, syscall
    ├── kernel/         # entry, memory, process, time
    ├── drivers/        # acpi, bus/pci, storage, usb, input, video, net, hpet
    ├── fs/             # fat32, ext2, devicefs, partition
    ├── libs/           # std, libc, limine.h
    └── userspace/      # shell, commands, programs/ (ai, mycraft)
```

### Commands
- help
- clear
- poweroff (QEMU only)
- sleep
- heap
- pci
- size
- usb
- colors
- ![](docs/screenshots/Screen3.png)

### Gaming?
- You are able to make games in this OS with linux-like syscalls and custom Standard Library
- What about 2d/3d? We have OpenGL like Driver "OpenPL" that is software rasterizer with vertex/fragment shaders
- example: MyCraft ![MyCraft](docs/screenshots/Screen2.png)

## Building
```bash
> sudo ./scripts/install.sh     # one-time: install dependencies
> ./scripts/build.sh            # configure + build + run in QEMU
> ./scripts/build.sh iso        # other targets: Kernel, build (boot.img), iso
```
Or with CMake directly:
```bash
> cmake -S . -B build
> cmake --build build --target run
```
All output (Kernel.elf, boot.img, disk.img, PlumOS.iso, qemu.log) goes to `build/`.
Or just click 'Build' button in your IDE with 'run' target selected. It will compile and run qemu
![](docs/screenshots/Screen4.png)