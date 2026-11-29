#include "main.hpp"
#include "arch/x86_64/syscall/syscall.h"
#include "std/printf.hpp"

namespace AI {
    static uint32_t be32(const uint32_t value) {
        return __builtin_bswap32(value);
    }

    bool MNISTDataset::Open(const char *images, const char *labels) {
        fd_images = sys_open(images, 0, 0);
        if (fd_images < 0) {
            std::printf("Cant open %s", std::Output::std_out, images);
            return false;
        }

        fd_labels = sys_open(labels, 0, 0);
        if (fd_labels < 0) {
            std::printf("Cant open %s", std::Output::std_out, labels);
            sys_close(fd_images);
            return false;
        }

        uint32_t header[4];
        sys_read(fd_images, reinterpret_cast<char *>(header), 16);
        if (be32(header[0]) != 2051) {
            std::printf("Bad magic in images");
            return false;
        }
        count = be32(header[1]);
        height = be32(header[2]);
        width = be32(header[3]);

        sys_read(fd_labels, reinterpret_cast<char *>(header), 8);
        if (be32(header[0]) != 2049) {
            std::printf("Bad magic in labels");
            return false;
        }
        if (be32(header[1]) != count) {
            std::printf("Count doesnt match %u %u", std::Output::std_out, header[1], count);
            return false;
        }

        if (width != 28 || height != 28) {
            std::printf("Bad width or height");
            return false;
        }

        init = true;
        return true;
    }

    bool MNISTDataset::GetSample(const uint32_t index, MNISTSample &sample) const {
        if (!init)
            return false;

        const uint64_t offset_img = 16 + index * width * height;
        const uint64_t offset_lab = 8 + index;

        sys_lseek(fd_labels, offset_lab, SEEK_SET);
        sys_read(fd_labels, reinterpret_cast<char *>(&sample.label), 1);

        sys_lseek(fd_images, offset_img, SEEK_SET);
        sys_read(fd_images, reinterpret_cast<char *>(&sample.pixels), width * height);

        return true;
    }

    uint32_t MNISTDataset::size() const {
        if (!init)
            return 0;
        return count;
    }
}
