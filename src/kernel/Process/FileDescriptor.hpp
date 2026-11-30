#pragma once
#include "std/types.hpp"
#include "std/vector.hpp"
#include "fs_types.hpp"

namespace vfs {
    class FileSystem;

    class FileObject {
        public:
            explicit FileObject(FileSystem& fs) : fs(fs) {}
            virtual ~FileObject() = default;

            u64 ref_count = 0;
        protected:
            FileSystem& fs;
            bool dirty = false;
    };

    class OpenFile {
        public:
            virtual ~OpenFile() = default;

            virtual int64_t read(void* buffer, size_t size) { return -1; }
            virtual int64_t write(const void* buffer, size_t size) { return -1; }
            virtual int64_t seek(int64_t offset, unsigned int whence) { return -1; }
            virtual int truncate(uint64_t lenght) { return -1; }
            [[nodiscard]] virtual int64_t size() const { return -1; }
            [[nodiscard]] virtual bool is_directory() const { return false; }
            virtual int Stat(stat* info) const { return -1; }
            virtual int getdents64(DirectoryEntry64 *dirent, unsigned int count) { return -1; }
            virtual void close() {}
            FileObject* object = nullptr;
            u64 ref_count = 0;

        protected:
            u64 position = 0;
            u32 flags = 0;
    };

    struct FDEntry {
        OpenFile* file = nullptr;
        uint32_t flags = 0;
    };

    class FileSystem {
    public:
        virtual ~FileSystem() = default;
        virtual OpenFile* open(const char* path, int flags) = 0;
        virtual int mkdir(const char *pathname, int mode) { return -1; }
    };

    struct Mount {
        char path[64];
        FileSystem* fs;
    };

    class VFS {
        std::vector<Mount> mounts;
        static bool mount_matches(const char* path, const char* mount);
        Mount *find_best_mount(const char* path, const char *&relative);

    public:
        ~VFS() = default;

        bool mount(const char* path, FileSystem* fs);
        bool unmount(const char* path);
        OpenFile* open(const char *path, int flags);
        int mkdir(const char *pathname, int mode);
    };

    extern VFS vfs;
}
