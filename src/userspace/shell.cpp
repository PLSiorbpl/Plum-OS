#include "shell.hpp"
#include "arch/x86_64/syscall/syscall.hpp"
#include "std/printf.hpp"
#include "std/string.hpp"
#include "std/iostream.hpp"

static OpenPL::Context ctx;

void list_commands(int argc, char** argv) {
    std::printf("&9\tCommands: &9%s", std::Output::std_out, commands[0].name);
    for (u32 i = 1; i < command_count; ++i) {
        std::printf("&9, %s", std::Output::std_out, commands[i].name);
    }
    std::printf("\n");
}

extern "C" void user_space_main() {
    //OpenPL::Framebuffer framebuffer = ctx.create_framebuffer(0, 0);
    //ctx.bind_framebuffer(framebuffer);
    sys_swap_framebuffer();
    sys_open("/dev/stdin", 0, 0); // fd0
    sys_open("/dev/stdout", 0, 0); // fd1
    sys_open("/dev/input/kbd", 0, 0); // fd2

    std::printf("\n&aPrintf(%/i %/u %/s %/x %/c %/l %/f) &c%i %u %s %x %c %l %f\n", std::Output::std_out, -6767, 6767, "LOL",
                0x00006677, 'j', 0x7FFFFFFFFFFFFFFF, 3.146767);
    std::printf("&f------------ &bPlum OS 64bit &f------------\n\n");

    list_commands(0, nullptr);

    char buffer[256];
    while (true) {
        std::printf("&fPlum-OS> ");
        sys_swap_framebuffer();
        const i64 n = sys_read(0, buffer, sizeof buffer - 1);
        if (n <= 0)
            continue;

        buffer[n] = '\0';
        if (buffer[n - 1] == '\n')
            buffer[n - 1] = '\0';

        if (buffer[0] != '\0')
            run_program(buffer);
    }
}

void run_program(char* buffer) {
    // Get command name from buffer
    char command_name[256] = {0};
    int k = 0; int j = 0;

    while (buffer[k] != '\0' && buffer[k] == ' ') k++;

    while (buffer[k] != '\0' && buffer[k] != ' ' && j < 255)
        command_name[j++] = buffer[k++];

    command_name[j] = '\0';

    // Get arguments from buffer
    char* args[32]; int argc = 0;
    k = 0;

    while (buffer[k] != '\0') {
        while (buffer[k] == ' ') k++;
        if (buffer[k] == '\0') break;

        args[argc++] = &buffer[k];

        while (buffer[k] != '\0' && buffer[k] != ' ')
            k++;
    }

    k = 0;
    while (buffer[k] != '\0') {
        if (buffer[k] != ' ') {
            k++;
        } else {
            buffer[k] = '\0';
            k++;
            while (buffer[k] == ' ') k++;
        }
    }

    bool found_command = false;
    for (u32 c = 0; c < command_count; ++c) {
        if (std::strcmp(command_name, commands[c].name) == 0) {
            commands[c].func(argc, args);
            found_command = true;
            break;
        }
    }

    if (!found_command) {
        std::printf("&7\tUnknown command: &c%s \n", std::Output::std_out, buffer);
        sys_sleep(250);
    }
}
