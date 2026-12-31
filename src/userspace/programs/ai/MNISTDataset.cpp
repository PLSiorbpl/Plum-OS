#include "main.hpp"
#include "arch/x86_64/syscall/syscall.hpp"
#include "kernel/time/Sleep.hpp"
#include "std/printf.hpp"
#include "libc/memory.hpp"

namespace AI {
    static uint32_t be32(const uint32_t value) {
        return __builtin_bswap32(value);
    }

    bool MNISTDataset::Open(const char *images, const char *labels) {
        uint64_t start = Time::tick;
        if (init)
            return false;

        fd_images = sys_open(images, 0, 0);
        if (fd_images < 0) {
            std::printf("Cant open %s", std::Output::std_out, images);
            return false;
        }

        fd_labels = sys_open(labels, 0, 0);
        if (fd_labels < 0) {
            std::printf("Cant open %s", std::Output::std_out, labels);
            sys_close(fd_images);
            fd_images = -1;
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

        cache_lab = static_cast<uint8_t *>(heap::malloc(8 + count));
        sys_lseek(fd_labels, 0, SEEK_SET);
        sys_read(fd_labels, reinterpret_cast<char *>(cache_lab), 8 + count);

        cache_img = static_cast<uint8_t *>(heap::malloc(16 + count * width * height));
        sys_lseek(fd_images, 0, SEEK_SET);
        sys_read(fd_images, reinterpret_cast<char *>(cache_img), 16 + count * width * height);

        init = true;
        const uint64_t stop = Time::tick;
        const uint64_t elapsed = stop - start;
        const uint64_t ms = elapsed * 10;
        std::printf("&aLoaded cache %fs\n", std::Output::std_out, (float)ms / 1000.0f);
        sys_swap_framebuffer();
        return true;
    }

    bool MNISTDataset::GetSample(const uint32_t index, MNISTSample &sample) const {
        if (!init)
            return false;

        const uint64_t offset_img = 16 + index * width * height;
        const uint64_t offset_lab = 8 + index;

        sample.label = cache_lab[offset_lab];

        memcpy(sample.pixels, cache_img + offset_img, width * height);

        return true;
    }

    uint32_t MNISTDataset::size() const {
        if (!init)
            return 0;
        return count;
    }

    void MNISTDataset::Close() {
        if (!init) return;
        init = false;

        if (fd_labels >= 0)
            sys_close(fd_labels);
        fd_labels = -1;
        if (fd_images >= 0)
            sys_close(fd_images);
        fd_images = -1;

        if (cache_img)
            heap::free(cache_img);
        if (cache_lab)
            heap::free(cache_lab);
    }
}
