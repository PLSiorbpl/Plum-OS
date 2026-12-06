#pragma once
#include "limine.h"
#include "std/types.hpp"

namespace PMM {
#ifndef PAGE_SIZE
    #define PAGE_SIZE 4096
#endif
    #define ALIGN_UP(value, alignment) (((value) + ((alignment) - 1)) & ~((alignment) - 1))
    #define ALIGN_DOWN(value, alignment) ((value) & ~((alignment) - 1))

    struct MemoryInfo {
        uint64_t total_pages;
        uint64_t used_pages;
        uint64_t free_pages;
    };

    extern uint8_t *bitmap;
    extern uint64_t max_address;
    extern uint64_t bitmap_phys;
    extern uint64_t bitmap_size;
    extern uint64_t total_pages;

    uint64_t bootstrap_allocate(uint64_t size, limine_memmap_response *memmap);
    bool initialize(limine_memmap_response *memmap);

    void reserve(uint64_t address, uint64_t size);
    void release(uint64_t address, uint64_t size);
    bool is_used(uint64_t address);


    uint64_t allocate_pages(uint64_t count);
    uint64_t allocate_page();
    void free_pages(uint64_t address, uint64_t count);
    void free_page(uint64_t address);

    MemoryInfo get_memory_info();
}
