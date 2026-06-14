#pragma once

#include <SDL3/SDL.h>

#include <memory>

namespace mao {

// --- RAII wrappers -----------------------------------------------------------
// SDL hands back raw C pointers/handles. We wrap each one so the matching
// SDL_Destroy* call happens automatically at scope exit (no manual cleanup,
// no leaks on the error paths).

struct SDLWindowDeleter {
    void operator()(SDL_Window* window) const noexcept { SDL_DestroyWindow(window); }
};

struct SDLRendererDeleter {
    void operator()(SDL_Renderer* renderer) const noexcept { SDL_DestroyRenderer(renderer); }
};

using WindowPtr = std::unique_ptr<SDL_Window, SDLWindowDeleter>;
using RendererPtr = std::unique_ptr<SDL_Renderer, SDLRendererDeleter>;

// Owns the SDL subsystem lifetime: SDL_Init in the ctor, SDL_Quit in the dtor.
// Declared as Game's first member so it is destroyed *last* - after the window
// and renderer are gone.
class SDLContext {
  public:
    explicit SDLContext(SDL_InitFlags flags);
    ~SDLContext();

    SDLContext(const SDLContext&) = delete;
    SDLContext& operator=(const SDLContext&) = delete;
    SDLContext(SDLContext&&) = delete;
    SDLContext& operator=(SDLContext&&) = delete;
};

// --- Game --------------------------------------------------------------------
// Owns the window/renderer and runs the main loop.
class Game {
  public:
    // max_frames == 0 -> run until the window is closed (normal play).
    // max_frames  > 0 -> render that many frames then exit (headless smoke test).
    explicit Game(int max_frames = 0);
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) = delete;
    Game& operator=(Game&&) = delete;

    // Runs the main loop. Returns a process exit code (0 == clean).
    int run();

  private:
    void process_events();
    void render();

    // Declaration order matters: sdl_ constructs first (SDL_Init) and destructs
    // last (SDL_Quit), bracketing the window and renderer.
    SDLContext sdl_;
    WindowPtr window_;
    RendererPtr renderer_;
    int max_frames_ = 0;
    bool running_ = true;
};

} // namespace mao
