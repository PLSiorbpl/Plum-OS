#pragma once
#include "../libs/std/types.hpp"

namespace Paging {
    #define PAGE_SIZE 4096
    #define PAGE_ADDRESS_MASK 0x000FFFFFFFFFF000ULL

    struct PageTable {
        uint64_t entries[512];
    } __attribute__((aligned(4096)));

    struct AddressSpace {
        PageTable* pml4;
        uint64_t physical_address;
    };

    extern AddressSpace *kernel_space;
    extern AddressSpace *process_space;

    uint64_t alloc_page();

    AddressSpace* CreateAddressSpace();
    bool MapPage(const AddressSpace* space, uint64_t virt, uint64_t phys, uint64_t flags);

    bool MapMemory(const AddressSpace* space, uint64_t virt, uint64_t phys, uint64_t size, uint64_t flags);

    void ActivateAddressSpace(AddressSpace* space);
    void DestroyAddressSpace(AddressSpace* space);

    void Init();

    constexpr uint64_t None         = 0;
    constexpr uint64_t Present      = (1ULL << 0);
    constexpr uint64_t Writable     = (1ULL << 1);
    constexpr uint64_t User         = (1ULL << 2);
    constexpr uint64_t WriteThrough = (1ULL << 3);
    constexpr uint64_t CacheDisable = (1ULL << 4);
    constexpr uint64_t Accessed     = (1ULL << 5);
    constexpr uint64_t Dirty        = (1ULL << 6);
    constexpr uint64_t LargePage    = (1ULL << 7);
    constexpr uint64_t PAT          = (1ULL << 7);
    constexpr uint64_t Global       = (1ULL << 8);
    constexpr uint64_t NoExecute    = (1ULL << 63);

    namespace Profile {
        constexpr uint64_t KernelCode =  Present | Global;
        constexpr uint64_t KernelData =  Present | Writable | NoExecute | Global;
        constexpr uint64_t KernelStack = Present | Writable | NoExecute;
        constexpr uint64_t UserCode =    Present | User;
        constexpr uint64_t UserData =    Present | Writable | User | NoExecute;
        constexpr uint64_t MMIO =        Present | Writable | CacheDisable | NoExecute;
        constexpr uint64_t VramWC =      Present | Writable | CacheDisable | NoExecute;
    }
}