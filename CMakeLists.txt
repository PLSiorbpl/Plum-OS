cmake_minimum_required(VERSION 3.28)

set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)
set(CMAKE_ASM_NASM_COMPILER nasm)
set(CMAKE_ASM_NASM_OBJECT_FORMAT elf64)

project(Plum-OS C CXX ASM_NASM)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(BOOT_DIR ${CMAKE_SOURCE_DIR}/boot)
set(SRC_DIR  ${CMAKE_SOURCE_DIR}/src)

# =========================================================
# Kernel

file(GLOB_RECURSE KERNEL_SOURCES CONFIGURE_DEPENDS
        ${SRC_DIR}/*.cpp
        ${SRC_DIR}/*.asm
)

include(vendor/uacpi/uacpi.cmake)

add_executable(Kernel ${KERNEL_SOURCES} ${UACPI_SOURCES})

target_include_directories(Kernel PRIVATE
        ${SRC_DIR}
        ${SRC_DIR}/libs
        ${SRC_DIR}/drivers/acpi   # uacpi_config.h
        ${UACPI_INCLUDES}
)

target_compile_definitions(Kernel PRIVATE UACPI_OVERRIDE_CONFIG)

target_compile_options(Kernel PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit -fno-rtti>
        $<$<COMPILE_LANGUAGE:C,CXX>:
            -m64 -ffreestanding -fno-exceptions -fno-stack-protector
            -fno-omit-frame-pointer -fno-strict-aliasing -fno-builtin
            -fno-pie -fno-pic -mcmodel=kernel -mno-red-zone
            -msse2 -mfpmath=sse -mno-avx
            -g -Wall -O3
        >
        $<$<COMPILE_LANGUAGE:ASM_NASM>:-g -F dwarf>
)

target_link_options(Kernel PRIVATE
        -m64 -nostdlib -no-pie -fuse-ld=lld
        -T ${BOOT_DIR}/linker.ld
)

set_target_properties(Kernel PROPERTIES
        SUFFIX ".elf"
        LINK_DEPENDS ${BOOT_DIR}/linker.ld
)

# =========================================================
# Images & emulator

include(cmake/image.cmake)   # targets: build, iso
include(cmake/qemu.cmake)    # target:  run
