#include "Paging.hpp"

#include "heap.hpp"
#include "std/types.hpp"
#include "mem_helper.hpp"
#include "libc/memory.hpp"
#include "PMM.hpp"

extern u64 kernel_address_vert;
extern u64 kernel_address_phys;

namespace Paging {
    AddressSpace kernel_space = {};
    AddressSpace *process_space = nullptr;

    AddressSpace *CreateAddressSpace() {
        auto *address_space = new AddressSpace();

        if (!address_space)
            return nullptr;

        address_space->physical_address = alloc_page();

        if (!address_space->physical_address) {
            delete address_space;
            return nullptr;
        }

        address_space->pml4 = reinterpret_cast<PageTable *>(to_virtual(address_space->physical_address));

        for (uint64_t i = 256; i < 512; i++) {
            address_space->pml4->entries[i] = kernel_space.pml4->entries[i];
        }

        return address_space;
    }

    void Init() {
        kernel_space.physical_address = alloc_page();
        kernel_space.pml4 = reinterpret_cast<PageTable *>(to_virtual(kernel_space.physical_address));
    }

    uint64_t alloc_page() {
        const uint64_t virt = to_virtual(PMM::allocate_page());
        memset(reinterpret_cast<void*>(virt), 0, 4096);
        return to_physical(virt);
    }

    bool MapPage(const AddressSpace *space, const uint64_t virt, const uint64_t phys, const uint64_t flags) {
        if (!space || !space->pml4)
            return false;

        if ((virt & 0xFFF) || (phys & 0xFFF))
            return false;

        const uint64_t pml4_i = (virt >> 39) & 0x1FF;
        const uint64_t pdpt_i = (virt >> 30) & 0x1FF;
        const uint64_t pd_i = (virt >> 21) & 0x1FF;
        const uint64_t pt_i = (virt >> 12) & 0x1FF;
        const bool user = flags & User;

        auto get_table = [&](uint64_t& entry) -> PageTable* {
            if (!(entry & Present)) {
                const uint64_t new_phys = alloc_page();

                if (!new_phys)
                    return nullptr;

                entry = new_phys | Present | Writable;
            }
            if (user)
                entry |= User;

            return reinterpret_cast<PageTable *>(to_virtual(entry & PAGE_ADDRESS_MASK));
        };

        PageTable* pdpt = get_table(space->pml4->entries[pml4_i]);
        if (!pdpt)
            return false;

        PageTable* pd = get_table(pdpt->entries[pdpt_i]);
        if (!pd)
            return false;

        PageTable* pt = get_table(pd->entries[pd_i]);
        if (!pt)
            return false;

        // mapping already exists
        if (pt->entries[pt_i] & Present)
            return false;

        pt->entries[pt_i] = phys | flags | Present;

        return true;
    }

    bool MapMemory(const AddressSpace *space, const uint64_t virt, const uint64_t phys, const uint64_t size, const uint64_t flags) {
        if (!space || !space->pml4)
            return false;

        if ((virt & 0xFFF) || (phys & 0xFFF))
            return false;

        if (size > UINT64_MAX - virt || size > UINT64_MAX - phys)
            return false;

        for (uint64_t offset = 0; offset < size; offset += PAGE_SIZE) {
            if (!MapPage(space, virt + offset, phys + offset, flags))
                return false;
        }

        return true;
    }

    void ActivateAddressSpace(AddressSpace *space) {
        auto pml4_phys = space->physical_address;
        asm volatile("mov %0, %%cr3" :: "r"(pml4_phys));
    }

    void DestroyAddressSpace(AddressSpace *space) {

    }
}
