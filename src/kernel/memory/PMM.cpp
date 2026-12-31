#include "PMM.hpp"
#include "mem_helper.hpp"
#include "libc/memory.hpp"
#include "kernel/log.hpp"

namespace PMM {
    uint8_t *bitmap = nullptr;
    uint64_t max_address = 0;
    uint64_t bitmap_phys = 0;
    uint64_t bitmap_size = 0;
    uint64_t total_pages = 0;

    uint64_t bootstrap_allocate(uint64_t size, limine_memmap_response *memmap) {
        size = ALIGN_UP(size, PAGE_SIZE);

        for (uint64_t i = 0; i < memmap->entry_count; i++) {
            const auto* entry = memmap->entries[i];

            if (entry->type != LIMINE_MEMMAP_USABLE)
                continue;

            if (entry->length < size)
                continue;

            return entry->base;
        }
        return 0;
    }

    bool initialize(limine_memmap_response *memmap) {
        max_address = 0;

        for (uint64_t i = 0; i < memmap->entry_count; i++) {
            const auto* entry = memmap->entries[i];
            if (entry->type != LIMINE_MEMMAP_USABLE) continue;
            const uint64_t end = entry->base + entry->length;

            if (end > max_address)
                max_address = end;
        }

        total_pages = max_address / PAGE_SIZE;
        bitmap_size = (total_pages + 7) / 8;

       bitmap_phys = bootstrap_allocate(bitmap_size, memmap);

        if (!bitmap_phys)
            return false;

        bitmap = reinterpret_cast<uint8_t *>(to_virtual(bitmap_phys));

        memset(bitmap, 0xFF, bitmap_size);

        uint64_t free = 0;
        uint64_t reserved = 0;
        for (uint64_t i = 0; i < memmap->entry_count; i++) {
            const auto* entry = memmap->entries[i];
            if (max_address < entry->base + entry->length) continue;

            const uint64_t start = ALIGN_UP(entry->base, PAGE_SIZE);
            const uint64_t end = ALIGN_DOWN(entry->base + entry->length, PAGE_SIZE);
            if (entry->type == LIMINE_MEMMAP_USABLE) {
                for (uint64_t j = start; j < end; j += PAGE_SIZE) {
                    const uint64_t page_index = j / PAGE_SIZE;
                    const uint64_t bitmap_index = page_index / 8;
                    const uint8_t mask = 1u << (page_index % 8);
                    bitmap[bitmap_index] &= ~mask;
                }
            }
            const uint64_t pages = (end - start) / PAGE_SIZE;

            if (entry->type == LIMINE_MEMMAP_USABLE)
                free += pages;
            else
                reserved += pages;
        }

        reserve(bitmap_phys, bitmap_size);
        log::info("MEM Info: free: %u used: %u", free, reserved);
        log::info("Max address: %x", max_address);
        log::info("Total pages: %l", total_pages);
        log::info("Bitmap size: %l", bitmap_size);
        log::info("Bitmap physical: %x", bitmap_phys);
        log::info("Bitmap virtual: %x", bitmap);
        return true;
    }

    void reserve(const uint64_t address, const uint64_t size) {
        if (size == 0 || address > UINT64_MAX - size)
            return;

        const uint64_t start = ALIGN_DOWN(address, PAGE_SIZE);
        const uint64_t end = ALIGN_UP(address+size, PAGE_SIZE);
        for (uint64_t i = start; i < end; i += PAGE_SIZE) {
            const uint64_t page_index = i / PAGE_SIZE;
            const uint64_t bitmap_index = page_index / 8;
            const uint8_t mask = 1u << (page_index % 8);
            bitmap[bitmap_index] |= mask;
        }
    }

    void release(const uint64_t address, const uint64_t size) {
        if (size == 0 || address > UINT64_MAX - size)
            return;

        const uint64_t start = ALIGN_DOWN(address, PAGE_SIZE);
        const uint64_t end = ALIGN_UP(address+size, PAGE_SIZE);
        for (uint64_t i = start; i < end; i += PAGE_SIZE) {
            const uint64_t page_index = i / PAGE_SIZE;
            const uint64_t bitmap_index = page_index / 8;
            const uint8_t mask = 1u << (page_index % 8);
            bitmap[bitmap_index] &= ~mask;
        }
    }

    void free_page(const uint64_t address) {
        release(address, PAGE_SIZE);
    }

    void free_pages(const uint64_t address, const uint64_t count) {
        release(address, count*PAGE_SIZE);
    }

    uint64_t allocate_page() {
        return allocate_pages(1);
    }

    uint64_t allocate_pages(const uint64_t count) {
        if (!count || count > total_pages)
            return 0;

        uint64_t free_count = 0;
        uint64_t start_page = 0;

        for (uint64_t page = 0; page < total_pages; page++) {
            const uint64_t bitmap_index = page / 8;
            const uint8_t mask = 1u << (page % 8);

            const bool used = (bitmap[bitmap_index] & mask) != 0;

            if (!used) {
                if (free_count == 0)
                    start_page = page;

                free_count++;

                if (free_count == count) {
                    reserve(start_page * PAGE_SIZE, count * PAGE_SIZE);
                    return start_page * PAGE_SIZE;
                }
            } else {
                free_count = 0;
            }
        }
        return 0;
    }

    bool is_used(const uint64_t address) {
        const uint64_t adr = ALIGN_DOWN(address, PAGE_SIZE);
        const uint64_t page_index = adr / PAGE_SIZE;
        const uint64_t bitmap_index = page_index / 8;
        const uint8_t mask = 1u << (page_index % 8);
        return (bitmap[bitmap_index] & mask) != 0;
    }
}
