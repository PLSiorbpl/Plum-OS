#include "kernel/process/fs_types.hpp"
#include "shell.hpp"
#include "arch/x86_64/syscall/syscall.hpp"
#include "drivers/input/Keyboard.hpp"
#include "drivers/net/sockets/tcp_socket.hpp"
#include "kernel/system.hpp"
#include "std/iostream.hpp"
#include "std/printf.hpp"
#include "std/string.hpp"
#include "userspace/programs/ai/main.hpp"
#include "userspace/programs/mycraft/main.hpp"

Command commands[] = {
    {
        "http", [](int argc, char** argv) {
            int server_num = tsock::socket();
            auto server = tsock::find_socket(server_num);

            server->bind(8080);
            server->listen();

            std::printf("HTTP server listening on port 8080\n");
            std::printf("Waiting for client...\n");

            while (true) {
                sys_swap_framebuffer();
                tsock::tcp_socket* client = nullptr;

                while (!client) {
                    auto key = std::cin();
                    if (key == kb::key_code::KEY_ESC) { if (client) client->close(); server->close(); return; }

                    client = server->accept();
                }

                std::printf("New HTTP client!\n");

                char request[2048] = {};
                const size_t received = client->recv(request, sizeof(request) - 1);

                if (received > 0) {
                    request[received] = '\0';

                    std::printf("Request:\n%s\n", std::Output::std_out, request);

                    const char response[] =
                        "HTTP/1.1 200 OK\r\n"
                        "Content-Type: text/html; charset=UTF-8\r\n"
                        "Connection: close\r\n"
                        "\r\n"
                        R"HTML(
                        <html>
                            <head>
                                <title>Plum-OS 64bit</title>
                                <style>
                                    body {
                                        background:#0b0b10; color:#ddd;
                                        font:16px Arial; text-align:center; padding:50px
                                    }
                                    h1 { color:#b46cff }
                                </style>
                            </head>
                            <body>
                                <h1>Plum-OS</h1>
                                <p>64bit UEFI kernel made in C++</p>
                                <p>HTTP server running!</p>
                            </body>
                        </html>
                        )HTML";
                    client->send(response, sizeof(response) - 1);
                }

                client->close();
            }

            server->close();
        }
    },{
        "mycraft", [](int argc, char** argv) {
            MyCraft::main(argc, argv);
        }
    }, {
        "sleep", [](int argc, char** argv) {
            uint64_t wait = 1;
            uint8_t unit = true; // ms, s
            bool us = false;
            if (argc > 1) {
                for (int i = 1; i < argc; i++) {
                    if (std::strcmp(argv[i], "-h") == 0) {
                        std::printf("&7Usage: &fsleep &e[OPTIONS]\n\n");
                        std::printf("&eOption     &fMeaning\n");
                        std::printf("&b-us        &7Micro-seconds mode\n");
                        std::printf("&b-ms        &7Mili-seconds mode\n");
                        std::printf("&b-s         &7Seconds mode\n");
                        std::printf("&b-t TIME    &7Time to wait\n");
                        std::printf("&b-h         &7This text\n");
                        return;
                    } else if (std::strcmp(argv[i], "-us") == 0) {
                        us = true;
                        unit = false;
                    } else if (std::strcmp(argv[i], "-ms") == 0) {
                        unit = false;
                    } else if (std::strcmp(argv[i], "-s") == 0) {
                        unit = true;
                    } else if (std::strcmp(argv[i], "-t") == 0) {
                        if (i+1 < argc) {
                            wait = std::str_to_int(argv[i+1]);
                        }
                    }
                }
            }
            std::printf("&a\tSleeping for &f%l ", std::Output::std_out, wait);
            auto unit_str = unit ? "seconds" : "mili-seconds";
            if (us)
                unit_str = "micro-seconds";
            std::printf("&a%s\n", std::Output::std_out, unit_str);
            auto time = unit ? wait * 1000 : wait * 1000; // 1000000
            if (us)
                time = wait;
            sys_sleep(time);
        }
    }, {
        "heap", [](int argc, char** argv) {
            bool show_all = false;
            if (argc > 0) {
                for (int i = 0; i < argc; i++) {
                    if (std::strcmp(argv[i], "-s") == 0) {
                        show_all = false;
                    } else if (std::strcmp(argv[i], "-l") == 0) {
                        show_all = true;
                    } else if (std::strcmp(argv[i], "-h") == 0) {
                        std::printf("&7Usage: &fheap &e[OPTIONS]\n\n");
                        std::printf("&eOption     &fMeaning\n");
                        std::printf("&b-l         &7Show all information about heap\n");
                        std::printf("&b-s         &7Show only summary\n");
                        std::printf("&b-h         &7This text\n");
                        return;
                    }
                }
            }
            sys_heap_dump(show_all);
        }
    }, {
        "pci", [](int argc, char** argv) {
            sys_pci_test();
        }
    }, {
        "usb", [](int argc, char** argv) {
            sys_usb();
        }
    }, {
        "colors", [](int argc, char** argv) {
            std::printf("&0 &&00 &1 &&11 &2 &&22 &3 &&33 &4 &&44 &5 &&55 &6 &&66 &7 &&77 &8 &&88 &9 &&99 &a &&aa &b &&bb &c &&cc &d &&dd &e &&ee &f &&ff\n");
        }
    }, {
        "partitions", [](int argc, char** argv) {
            sys_list_parts();
        }
    }, {
        "ls", [](int argc, char** argv) {
            const char* path = "/";
            if (argc >= 2)
                path = argv[1];

            int fd = sys_open(path, 0, 0);

            if (fd < 0) {
                std::printf("&fls: &ccannot open directory\n");
                return;
            }

            char buffer[4096];

            while (true) {
                int bytes = sys_getdents64(fd, (DirectoryEntry64 *)buffer, sizeof(buffer));

                if (bytes < 0) {
                    std::printf("&fls: &cgetdents failed\n");
                    break;
                }
                if (bytes == 0)
                    break;

                int offset = 0;
                while (offset < bytes) {
                    auto* entry = reinterpret_cast<DirectoryEntry64*>(buffer + offset);

                    if (entry->type == DirectoryEntryType64::Directory) {
                        if (std::strcmp(entry->name, ".") == 0 || std::strcmp(entry->name, "..") == 0)
                            std::printf("&d%s\t", std::Output::std_out, entry->name);
                        else
                            std::printf("&9%s\t", std::Output::std_out, entry->name);
                    } else if (entry->type == DirectoryEntryType64::File)
                        std::printf("&a%s\t", std::Output::std_out, entry->name);
                    else
                        std::printf("&f%s\t", std::Output::std_out, entry->name);

                    offset += entry->entry_size;
                }
            }

            sys_close(fd);
            std::printf("\n");
        }
    }, {
        "cat", [](int argc, char** argv) {
            if (argc < 2) {
                std::printf("&fUsage: cat <file>\n");
                return;
            }
            const char* path = "/";
            path = argv[1];

            int fd = sys_open(path, 0, 0);
            if (fd < 0) {
                std::printf("&fcat: &ccannot open file\n");
                return;
            }

            char buffer[4096] = {};

            while (true) {
                long bytes = sys_read(fd, buffer, sizeof(buffer));

                if (bytes < 0) {
                    std::printf("&fcat: &ccannot read file content %i\n", std::Output::std_out, bytes);
                    break;
                }

                if (bytes == 0)
                    break;

                std::printf("&7%s", std::Output::std_out, buffer);
            }

            sys_close(fd);
            std::printf("\n");
        }
    }, {
        "write", [](int argc, char** argv) {
            if (argc < 3) {
                std::printf("Usage: write <path> <text>\n");
                return;
            }

            int fd = sys_open(argv[1], O_CREAT | O_RDWR, 0);
            if (fd < 0) {
                std::printf("&fwrite: &ccannot open file\n");
                return;
            }

            const char *text = argv[2];
            size_t len = std::strlen(text);

            long written = sys_write(fd, text, len);

            if (written < 0 || static_cast<size_t>(written) != len) {
                std::printf("&cFailed to write entire text\n");
                sys_close(fd);
                return;
            }

            sys_close(fd);

            std::printf("&7Written %u bytes to %s\n", std::Output::std_out, len, argv[1]);
        }
    }, {
        "mkdir", [](int argc, char** argv) {
            if (argc < 2) {
                std::printf("Usage: mkdir <path>\n");
                return;
            }

            for (int i = 1; i < argc; i++) {
                if (sys_mkdir(argv[i], 0) != 0) {
                    std::printf("&fmkdir: &ccannot create directory %s\n", std::Output::std_out, argv[i]);
                }
            }
        }
    }, {
        "ai", [](int argc, char** argv) {
            AI::main(argc, argv);
        }
    }, {
        "random", [](int argc, char** argv) {
            std::printf("your lucky number is: %u!\n", std::Output::std_out, sys_rand());
        }
    }, {
        "fortune", [](int argc, char** argv) {
            char fortune[256] = "basic ahh fortune";
            switch (sys_rand() % 8) {
                case 0:
                    std::strcpy(fortune, "You will get a good sleep tonight.");
                    break;
                case 1:
                    std::strcpy(fortune, "You will become very rich in the near future.");
                    break;
                case 2:
                    std::strcpy(fortune, "Find friends in your enemies.");
                    break;
                case 3:
                    std::strcpy(fortune, "Keep your friends close and your enemies closer.");
                    break;
                case 4:
                    std::strcpy(fortune, "What is the meaning of life? Soon, you will find out!");
                    break;
                case 5:
                    std::strcpy(fortune, "In case you you didn't notice, you this read wrong.");
                    break;
                case 6:
                    std::strcpy(fortune, "Tools are only good at their job, so don't use them for anything else.");
                    break;
                case 7:
                    std::strcpy(fortune, "Buddy, you're cooked.");
                    break;
            }
            std::printf("%s\n", std::Output::std_out, fortune);
        }
    }
};

const u32 command_count = sizeof(commands) / sizeof(Command);
