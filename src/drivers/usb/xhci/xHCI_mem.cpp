#include "xHCI_mem.hpp"

#include "libc/memory.hpp"

#include "kernel/log.hpp"
#include "kernel/memory/heap.hpp"
#include "kernel/memory/Paging.hpp"
#include "kernel/memory/mem_helper.hpp"

namespace USB {
    uintptr_t xhci_map_mmio(const uint64_t pci_bar_address, const uint32_t bar_size) {
        Paging::MapMemory(&Paging::kernel_space, pci_bar_address, pci_bar_address, bar_size, Paging::Profile::MMIO);
        return pci_bar_address;
    }

    void *alloc_xhci_memory(const uint64_t size, const uint64_t alignment, const uint64_t boundary) {
        if (size == 0) {
            log::error("Attempted DMA allocation with size 0!\n");
        }

        if (alignment == 0) {
            log::error("Attempted DMA allocation with alignment 0!\n");
        }

        if (boundary == 0) {
            log::error("Attempted DMA allocation with boundary 0!\n");
        }

        void* memblock = heap::malloc_boundry(size, alignment, boundary);

        if (!memblock) {
            log::error("======= MEMORY ALLOCATION FAILED =======\n");
        }

        memset(memblock, 0, size);
        return memblock;
    }

    void free_xhci_memory(void *ptr) {
        //heap::free_boundry(ptr);
    }

    uintptr_t xhci_get_physical_addr(const void *vaddr) {
        const auto paddr = to_physical(vaddr);
        return paddr;
    }
}
