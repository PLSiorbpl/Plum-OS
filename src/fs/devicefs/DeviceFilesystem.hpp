#pragma once
#include "drivers/input/Keyboard.hpp"
#include "std/string.hpp"
#include "kernel/process/FileDescriptor.hpp"
#include "std/printf.hpp"
#include "std/unique.hpp"
#include "kernel/system.hpp"

namespace fs {
    struct BlockDevice {
        const char* name;
        vfs::OpenFile* device;
    };

    class DeviceFileSystem : public vfs::FileSystem {
        std::vector<std::unique_ptr<BlockDevice>> devices;

    public:
        bool register_device(const char* name, vfs::OpenFile* device);

        vfs::OpenFile* open(const char *path, int flags) override;
        void close(const vfs::OpenFile *file);
    };

    class stdoutObject : public vfs::OpenFile {
    public:
        int64_t write(const void* buffer, size_t size) override {
            return systemPL::console_tty.write(static_cast<const char*>(buffer), size);
        }
    };

    class stdinObject : public vfs::OpenFile {
    public:
        int64_t read(void* buffer, size_t size) override {
            return systemPL::console_tty.read(static_cast<char*>(buffer), size);
        }
    };

    class input_kbd : public vfs::OpenFile {
    public:
        int64_t read(void* buffer, size_t size) override {
            *static_cast<input::key*>(buffer) = kb::read_key();
            return 1;
        }
    };
}
