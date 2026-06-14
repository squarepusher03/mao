#include "Game.hpp"

#include <SDL3/SDL_main.h>

#include <cstdlib>
#include <exception>
#include <iostream>

#ifndef NDEBUG
#include <charconv>
#include <string_view>

namespace {

// Parse "--frames N". Returns 0 (run normally) when absent or invalid.
// Debug builds only: NDEBUG is defined in Release, so shipping builds neither
// compile nor expose this developer flag.
int parse_frames(int argc, char* argv[]) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string_view{argv[i]} == "--frames") {
            const std::string_view value{argv[i + 1]};
            int frames = 0;
            const auto [ptr, ec] =
                std::from_chars(value.data(), value.data() + value.size(), frames);
            if (ec == std::errc{} && frames > 0) {
                return frames;
            }
        }
    }
    return 0;
}

} // namespace
#endif

int main(int argc, char* argv[]) {
#ifndef NDEBUG
    const int max_frames = parse_frames(argc, argv);
#else
    (void)argc;
    (void)argv;
    const int max_frames = 0;
#endif
    try {
        mao::Game game{max_frames};
        return game.run();
    } catch (const std::exception& ex) {
        std::cerr << "fatal: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }
}
