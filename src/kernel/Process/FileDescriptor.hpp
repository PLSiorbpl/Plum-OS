#pragma once
#include "std/types.hpp"
#include "std/vector.hpp"
#include "fs_types.hpp"
#include <cerrno>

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
            int64_t seek(int64_t offset, unsigned int whence) {
                i64 base = 0;
                switch (whence) {
                    case SEEK_SET:
                        base = 0;
                        break;
                    case SEEK_CUR:
                        base = position;
                        break;
                    case SEEK_END:
                        base = size();
                        if (base < 0)
                            return -1;
                        break;
                    default:
                        return -EINVAL;
                        break;
                }

                if (offset > 0 && base > INT64_MAX - offset) return -1;
                if (offset < 0 && base < INT64_MIN - offset)  return -1;
                if (base + offset < 0) return -1;

                return position = base + offset;
            }
            virtual int truncate(uint64_t length) { return -1; }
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
