#include "syscall.h"

#include <kernel/Sleep.hpp>

#include "arch/x86_64/Common/Common.hpp"
#include "Drivers/Keyboard.hpp"
#include "Drivers/PCI.hpp"
#include "Drivers/GPU/framebuffer.hpp"
#include "Drivers/USB/xHCI/xHCI.hpp"
#include "kernel/system.hpp"
#include "kernel/Memory/heap.hpp"
#include "../../../Drivers/Network/Sockets/socket.hpp"
#include "Drivers/Network/Drivers/RTL8139.hpp"
#include "Drivers/Network/IPv4/TCP.hpp"
#include "kernel/Process/Process_manager.hpp"
#include "ksyscall.hpp"

extern "C" u64 user_rsp = 0;

extern "C" u64 user_rcx = 0;
extern "C" u64 user_r11 = 0;

extern "C" void swap_thread(u64 new_thread);

auto validate_user_ptr = [](const u64 ptr) -> bool {
    return ptr != 0;
};

extern "C" u64 dispatch_syscall(syscall_regs *regs) {
    switch (static_cast<syscall_id>(regs->id)) {

        // unsigned int fd, char* buf, size_t count
        case syscall_id::write:
            return kwrite(regs->arg1, (char *)regs->arg2, regs->arg3);

        // unsigned int fd, char* buf, size_t count
        case syscall_id::read:
            return kread(regs->arg1, (char *)regs->arg2, regs->arg3);

        // char *filename, const int flags, const int mode
        case syscall_id::open:
            return kopen((char *)regs->arg1, regs->arg2, regs->arg3);

        // unsigned int fd
        case syscall_id::close:
            return kclose(regs->arg1);

        // char *filename, vfs::FileStat *statbuf
        case syscall_id::stat:
            return kstat(reinterpret_cast<char *>(regs->arg1), reinterpret_cast<stat *>(regs->arg2));

        // unsigned int fd, vfs::FileStat *statbuf
        case syscall_id::fstat:
            return kfstat(regs->arg1, reinterpret_cast<stat *>(regs->arg2));

        // char *filename, vfs::FileStat *statbuf
        case syscall_id::lstat:
            return klstat(reinterpret_cast<char *>(regs->arg1), reinterpret_cast<stat *>(regs->arg2));

        // unsigned int fd, uint64_t offset, unsigned int whence
        case syscall_id::lseek:
            return klseek(regs->arg1, regs->arg2, regs->arg3);

        // unsigned int fd
        case syscall_id::dup:
            return kdup(regs->arg1);

        // unsigned int oldfd, unsigned int newfd
        case syscall_id::dup2:
            return kdup2(regs->arg1, regs->arg2);

        // int status
        case syscall_id::exit:
            vfs::exit_current();
            return 0;

        // u64 milliseconds
        case syscall_id::nanosleep:
            Time::Sleep(regs->arg1);
            return 0;

        // char *filename, uint64_t lenght
        case syscall_id::truncate:
            return ktruncate(reinterpret_cast<char *>(regs->arg1), regs->arg2);

        // unsigned int fd, uint64_t lenght
        case syscall_id::ftruncate:
            return kftruncate(regs->arg1, regs->arg2);

        case syscall_id::mkdir:
            return kmkdir(reinterpret_cast<char *>(regs->arg1), regs->arg2);

        // unsigned int fd, linux_dirent64 *dirent, unsigned int count
        case syscall_id::getdents64:
            return kgetdents64(regs->arg1, (DirectoryEntry64 *)regs->arg2, regs->arg3);

        case syscall_id::pci:
            PCI::Test();
            return 0;

        case syscall_id::heap:
            heap::dump_heap(regs->arg1);
            return 0;

        case syscall_id::swap_framebuffer:
            systemPL::fb.swap();
            return 0;

        case syscall_id::list_partitions:
            systemPL::partition_manager.list_partitions();
            return 0;

        case syscall_id::USB:
            USB::m_xhci_driver.process_pending_port_changes();
            return 0;

        case syscall_id::rand:
            return krand();

        case syscall_id::randinit: // again this is temporary
            return krandinit(regs->arg1);

        case syscall_id::OpenPL: {
            const auto ctx = reinterpret_cast<OpenPL::Context *>(regs->arg1);
            ctx->Swap();
            return 0;
        }
        case syscall_id::socket: {
            if (static_cast<bool>(regs->arg3) == false)
                return soc::recv(static_cast<int>(regs->arg1), *reinterpret_cast<soc::udp_recv_packet *>(regs->arg2), static_cast<int>(regs->arg4));
            return soc::sendto(static_cast<int>(regs->arg1), *reinterpret_cast<soc::udp_send_packet *>(regs->arg2));
        }
        case syscall_id::tcp_socket: {
            const auto tcp = reinterpret_cast<tsock::tcp_syscall *>(regs->arg1);
            if (static_cast<bool>(regs->arg2) == false)
                return 0;
            NET::send_tcp(&RTL8139::driver, tcp->sock, tcp->flags, tcp->data, tcp->size);
            return 0;
        }
        default:
            return static_cast<u64>(-1); // ENOSYS
    }
}
