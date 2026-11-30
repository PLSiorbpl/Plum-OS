#pragma once
#include "std/types.hpp"

#define O_RDONLY  0
#define O_WRONLY  1
#define O_RDWR    2
#define O_CREAT   0100
#define O_EXCL    0200
#define O_TRUNC   01000
#define O_APPEND  02000

// SEEK_Modes
enum {
    SEEK_SET = 0,
    #define SEEK_SET 0
    SEEK_CUR = 1,
    #define SEEK_CUR 1
    SEEK_END = 2,
    #define SEEK_END 2
    SEEK_DATA = 3,
    #define SEEK_DATA 3
    SEEK_HOLE = 4,
    #define SEEK_HOLE 4
    SEEK_MAX = 5
    #define SEEK_MAX  SEEK_HOLE
};

// Dirent

// Stat
enum {
    S_IFSOCK  = 0140000,
    #define S_IFSOCK S_IFSOCK
    S_IFLNK   = 0120000,
    #define S_IFLNK S_IFLNK
    S_IFREG   = 0100000,
    #define S_IFREG S_IFREG
    S_IFBLK   = 0060000,
    #define S_IFBLK S_IFBLK
    S_IFDIR   = 0040000,
    #define S_IFDIR S_IFDIR
    S_IFCHR   = 0020000,
    #define S_IFCHR S_IFCHR
    S_IFIFO  = 0010000,
    #define S_IFIFO S_IFIFO
};

#define S_IFMT    0170000

struct stat {
    unsigned long   st_dev;
    unsigned long   st_ino;
    unsigned int    st_mode; // File Type + Permission
    unsigned int    st_nlink;
    unsigned int    st_uid;
    unsigned int    st_gid;
    unsigned long   st_rdev;
    unsigned long   __pad1;
    long            st_size;
    int             st_blksize;
    int             __pad2;
    long            st_blocks;
    long            st_atime; // Access
    unsigned long   st_atime_nsec;
    long            st_mtime; // Modification
    unsigned long   st_mtime_nsec;
    long            st_ctime; // Status Change
    unsigned long   st_ctime_nsec;
    unsigned int    __unused4;
    unsigned int    __unused5;
};

enum class DirectoryEntryType64 : u8 {
    Unknown = 0,
    Fifo = 1,
    CharacterDevice = 2,
    Directory = 4,
    BlockDevice = 6,
    File = 8,
    SymLink = 10,
    Socket = 12,
};

struct DirectoryEntry64 {
    u64 inode;
    i64 offset;
    u16 entry_size;
    DirectoryEntryType64 type;
    char name[];
} __attribute__((packed));
