#pragma once
#include "libc/memory.hpp"
#include "ahci_helper.hpp"
#include "ahci_port.hpp"

namespace drivers::ahci {
    class ahci_device {
    public:
        explicit ahci_device(ahci_port* port, const bool is_active) : port(port), active(is_active) { }
        ~ahci_device() = default;

        bool initialize();

        bool read(const u64 start, const u32 count, u16* buffer) const {
            if (count == 0)
                return true;
            if (!buffer || !port || sector_size == 0)
                return false;

            return port->read(start, count, buffer, sector_size);
        }

        bool read_bytes(const u64 start, const u64 offset, const u32 count, u16* buffer) const {
            if (count == 0)
                return true;
            if (!buffer || !port || sector_size == 0)
                return false;

            auto* out = reinterpret_cast<u8*>(buffer);
            u32 remaining = count;
            u64 current_sector = start + offset / sector_size;
            const u32 offset_in_sector = static_cast<u32>(offset % sector_size);

            if (offset_in_sector != 0 || remaining < sector_size) {
                const u32 available = sector_size - offset_in_sector;
                const u32 chunk = remaining < available ? remaining : available;
                if (!read_partial_sector(current_sector, offset_in_sector, chunk, out))
                    return false;
                out += chunk;
                remaining -= chunk;
                current_sector++;
            }

            if ((reinterpret_cast<u64>(out) & 1) == 0) {
                u32 max_sectors = (MAX_PRDT_SIZE - 1) * 4096 / sector_size;
                if (max_sectors > 0xFFFF)
                    max_sectors = 0xFFFF;

                while (remaining >= sector_size) {
                    u32 sectors = remaining / sector_size;
                    if (sectors > max_sectors)
                        sectors = max_sectors;
                    if (!read(current_sector, sectors, reinterpret_cast<u16*>(out)))
                        return false;
                    out += sectors * sector_size;
                    remaining -= sectors * sector_size;
                    current_sector += sectors;
                }
            }

            while (remaining > 0) {
                const u32 chunk = remaining < sector_size ? remaining : sector_size;
                if (!read_partial_sector(current_sector, 0, chunk, out))
                    return false;
                out += chunk;
                remaining -= chunk;
                current_sector++;
            }
            return true;
        }

        bool write(const u64 start, const u32 count, const u16* buffer) const {
            if (count == 0)
                return true;
            if (!buffer || !port || sector_size == 0)
                return false;

            return port->write(start, count, buffer, sector_size);
        }

        bool write_bytes(const u64 start, const u64 offset, const u32 count, const u16* buffer) const {
            if (count == 0)
                return true;
            if (!buffer || !port || sector_size == 0)
                return false;

            u32 remaining = count;
            u64 current_sector = start + offset / sector_size;
            u32 offset_in_sector = static_cast<u32>(offset % sector_size);
            u32 buffer_offset = 0;

            auto* temp = static_cast<u16*>(heap::malloc_align(sector_size, 0x1000));

            if (!temp)
                return false;

            while (remaining > 0) {
                const u32 available = sector_size - offset_in_sector;
                const u32 chunk = remaining < available ? remaining : available;

                if (chunk != sector_size) {
                    if (!read(current_sector, 1, temp)) {
                        heap::free_align(temp);
                        return false;
                    }
                }

                memmove(reinterpret_cast<u8*>(temp) + offset_in_sector, reinterpret_cast<const u8*>(buffer) + buffer_offset, chunk);

                if (!port->write(current_sector, 1, temp, sector_size)) {
                    heap::free_align(temp);
                    return false;
                }

                remaining -= chunk;
                buffer_offset += chunk;
                current_sector++;
                offset_in_sector = 0;
            }

            heap::free_align(temp);
            return true;
        }

        [[nodiscard]] const char* get_model() const { return model; }
        [[nodiscard]] const char* get_firmware() const { return firmware; }
        [[nodiscard]] u64 get_sector_count() const { return sector_count; }
        [[nodiscard]] u64 get_sector_size() const { return sector_size; }
        [[nodiscard]] bool is_active() const { return active; }
    private:
        bool read_partial_sector(const u64 sector, const u32 offset, const u32 len, u8* out) const {
            const auto temp = static_cast<u16*>(heap::malloc_align(sector_size, 0x1000));
            if (!temp)
                return false;
            const bool ok = read(sector, 1, temp);
            if (ok)
                memmove(out, reinterpret_cast<u8*>(temp) + offset, len);
            heap::free_align(temp);
            return ok;
        }

        ahci_port* port = nullptr;

        char model[41] = {};
        char firmware[9] = {};
        u64 sector_count = 0;
        u32 sector_size = 512;
        bool active = false;
    };
}
