#include "Drivers/fs/ext2/ext2.hpp"
#include "kernel/Memory/heap.hpp"
#include "kernel/Process/fs_types.hpp"
#include <cstdlib>

namespace fs::ext2 {
    Ext2File::Ext2File(Ext2& ext2_data, const Inode& inode, u32 ino) : FileObject(ext2_data), inode(inode), ino(ino) { }

    Ext2File::~Ext2File() { get_fs().evict(ino); }

    Ext2OpenFile::Ext2OpenFile(Ext2File& file) {
        object = &file;
        file.ref_count++;
        this->contents = heap::malloc(size());
        file.get_fs().resolve_inode(file.inode, this->contents);
    }

    Ext2OpenFile::~Ext2OpenFile() {
        heap::free(contents);
        if (--object->ref_count == 0)
            delete object;
    }

    int64_t Ext2OpenFile::read(void* buffer, size_t size) {
        if (!buffer || is_directory())
            return -1;

        u64 file_size = this->size();
        if (size > file_size - position)
            size = file_size - position;
        if (position >= file_size)
            return 0;

        memcpy(buffer, static_cast<u8*>(contents) + position, size);
        position += size;
        return size;
    }

    static DirectoryEntryType64 to_dirent_type(DirectoryEntryType type) {
        switch (type) {
            case DirectoryEntryType::File:
                return DirectoryEntryType64::File;
            case DirectoryEntryType::Directory:
                return DirectoryEntryType64::Directory;
            case DirectoryEntryType::CharacterDevice:
                return DirectoryEntryType64::CharacterDevice;
            case DirectoryEntryType::BlockDevice:
                return DirectoryEntryType64::BlockDevice;
            case DirectoryEntryType::Fifo:
                return DirectoryEntryType64::Fifo;
            case DirectoryEntryType::Socket:
                return DirectoryEntryType64::Socket;
            case DirectoryEntryType::SymLink:
                return DirectoryEntryType64::SymLink;
            default:
                return DirectoryEntryType64::Unknown;
        }
    }

    int Ext2OpenFile::getdents64(DirectoryEntry64* dirent, unsigned int count) {
        if (count == 0)
            return 0;
        if (!is_directory())
            return -1;

        u64 offset = 0;
        while (position < size()) {
            auto* entry = reinterpret_cast<DirectoryEntry*>(static_cast<u8*>(contents) + position);
            if (entry->entry_size == 0)
                break;
            if (entry->inode != 0) {
                u16 reclen = (offsetof(DirectoryEntry64, name) + entry->name_length + 1 + 7) & ~7;
                if (offset + reclen > count)
                    break;

                auto* current = reinterpret_cast<DirectoryEntry64*>(reinterpret_cast<u8*>(dirent) + offset);
                current->inode = entry->inode;
                current->offset = position + entry->entry_size;
                current->entry_size = reclen;
                current->type = to_dirent_type(entry->type);
                memcpy(current->name, entry->name, entry->name_length);
                current->name[entry->name_length] = '\0';
                offset += reclen;
            }

            position += entry->entry_size;
        }

        return offset;
    }

    int Ext2OpenFile::truncate(uint64_t length) {
        auto& inner_file = file();
        auto* inode = &inner_file.inode;
        auto old_size = size();

        inner_file.get_fs().truncate_inode(*inode, old_size, length);
        inode->size_bytes_lo = static_cast<u32>(length & 0xFFFFFFFF);
        inode->size_bytes_hi = static_cast<u32>(length >> 32);
        inner_file.get_fs().write_inode(inner_file.ino, inner_file.inode);

        auto* new_content = heap::malloc(length);
        if (length > old_size) {
            memcpy(new_content, contents, old_size);
            memset(static_cast<u8*>(new_content) + old_size, '\0', length - old_size);
        }
        else {
            memcpy(new_content, contents, length);
        }
        heap::free(contents);
        contents = new_content;

        return 0;
    }

    void Ext2OpenFile::close() {
        delete this;
    }
};
