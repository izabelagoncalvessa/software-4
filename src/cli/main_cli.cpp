#include "opentwinpcb.hpp"

#include <iostream>
#include <algorithm>

#if defined(_WIN32)
#include <cstdlib>
#endif

namespace {
void print_usage() {
    std::cout << "Usage: otpcb_cli <command> [--root <path>]" << std::endl;
    std::cout << "Commands: prep, segment, vector, vias, connect, twin, all" << std::endl;
}

void set_root_env(const std::string& root) {
#if defined(_WIN32)
    _putenv_s("OTPCB_ROOT", root.c_str());
#else
    setenv("OTPCB_ROOT", root.c_str(), 1);
#endif
}
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage();
        return 1;
    }
    std::string command = argv[1];
    std::string rootOverride;
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--root" && i + 1 < argc) {
            rootOverride = argv[++i];
        } else if (arg.rfind("--root=", 0) == 0) {
            rootOverride = arg.substr(7);
        }
    }
    if (!rootOverride.empty()) {
        set_root_env(rootOverride);
    }

    try {
        auto ctx = otpcb::make_context(command);
        auto execute_all = [&]() {
            otpcb::run_prep(ctx);
            otpcb::run_segment(ctx);
            otpcb::run_vectorize(ctx);
            otpcb::run_vias(ctx);
            otpcb::run_connect(ctx);
            otpcb::run_twin(ctx);
        };
        if (command == "prep") {
            otpcb::run_prep(ctx);
        } else if (command == "segment") {
            otpcb::run_segment(ctx);
        } else if (command == "vector") {
            otpcb::run_vectorize(ctx);
        } else if (command == "vias") {
            otpcb::run_vias(ctx);
        } else if (command == "connect") {
            otpcb::run_connect(ctx);
        } else if (command == "twin") {
            otpcb::run_twin(ctx);
        } else if (command == "all" || command == "pipeline") {
            execute_all();
        } else {
            print_usage();
            return 1;
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << std::endl;
        return 2;
    }
    return 0;
}