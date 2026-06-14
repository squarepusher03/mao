#include "Game.hpp"

#include <stdexcept>
#include <string>
#include <string_view>

namespace mao {

namespace {

// Raise a std::runtime_error with SDL's last error message appended.
[[noreturn]] void throw_sdl_error(std::string_view what) {
    throw std::runtime_error(std::string{what} + ": " + SDL_GetError());
}

constexpr int kWindowWidth = 1024;
constexpr int kWindowHeight = 768;
constexpr Uint32 kFrameDelayMs = 16; // ~60 fps cap; also keeps the smoke test cheap.

SDL_Window* create_window() {
    SDL_Window* window = SDL_CreateWindow("Mao", kWindowWidth, kWindowHeight, SDL_WINDOW_RESIZABLE);
    if (window == nullptr) {
        throw_sdl_error("SDL_CreateWindow failed");
    }
    return window;
}

SDL_Renderer* create_renderer(SDL_Window* window) {
    // nullptr name -> SDL picks the best available driver (accelerated, else software).
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (renderer == nullptr) {
        throw_sdl_error("SDL_CreateRenderer failed");
    }
    return renderer;
}

} // namespace

SDLContext::SDLContext(SDL_InitFlags flags) {
    if (!SDL_Init(flags)) { // SDL3: returns true on success.
        throw_sdl_error("SDL_Init failed");
    }
}

SDLContext::~SDLContext() {
    SDL_Quit();
}

Game::Game(int max_frames)
    : sdl_(SDL_INIT_VIDEO), window_(create_window()), renderer_(create_renderer(window_.get())),
      max_frames_(max_frames) {}

Game::~Game() = default;

int Game::run() {
    int frame = 0;
    while (running_) {
        process_events();
        render();
        if (max_frames_ > 0 && ++frame >= max_frames_) {
            running_ = false;
        }
        SDL_Delay(kFrameDelayMs);
    }
    return 0;
}

void Game::process_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            running_ = false;
            break;
        case SDL_EVENT_KEY_DOWN:
            if (event.key.key == SDLK_ESCAPE) {
                running_ = false;
            }
            break;
        default:
            break;
        }
    }
}

void Game::render() {
    // Card-table felt green.
    SDL_SetRenderDrawColor(renderer_.get(), 0x12, 0x6E, 0x37, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(renderer_.get());
    SDL_RenderPresent(renderer_.get());
}

} // namespace mao
