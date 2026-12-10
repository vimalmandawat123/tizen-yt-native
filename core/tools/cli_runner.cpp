#include "tvcore/core_api.h"
#include <iostream>
#include <string>

static void cli_log(int level, const char* msg) {
    std::cerr << "[LOG " << level << "] " << msg << "\n";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage:\n"
                  << "  cli_runner --home\n"
                  << "  cli_runner --search <query>\n"
                  << "  cli_runner --play <video_id>\n";
        return 1;
    }

    tvcore_init(".", cli_log);
    std::string cmd = argv[1];
    char* result = nullptr;

    if (cmd == "--home") {
        result = tvcore_get_home();
    } else if (cmd == "--search" && argc >= 3) {
        result = tvcore_search(argv[2]);
    } else if (cmd == "--play" && argc >= 3) {
        result = tvcore_get_player(argv[2]);
    } else {
        std::cerr << "Unknown or incomplete command.\n";
        tvcore_shutdown();
        return 1;
    }

    if (result) {
        std::cout << result << "\n";
        tvcore_free_string(result);
    }

    tvcore_shutdown();
    return 0;
}
