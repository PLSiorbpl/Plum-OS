#pragma once
#include "drivers/storage/ahci/ahci_device.hpp"
#include "fs/partition/partition_manager.hpp"
#include "Data_structures.hpp"
#include "FAT32FileSystem.hpp"

namespace fs::FAT32 {
    class fat32_manager {
    public:
        fat32_manager() = default;
        ~fat32_manager();
        void init(drivers::ahci::ahci_device &dev);
        void mount();
        static bool validate_fat32(const BPB &bpb);
    private:

        drivers::ahci::ahci_device *device = nullptr;
        partition::partition_manager part_manager;
        std::vector<fat_info> fat_partitions;
        std::vector<FAT32FileSystem> fatfile_systems;
    };
}
