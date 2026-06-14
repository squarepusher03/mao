# Mao

An SDL3 card game, written in C++20. This repo is currently a **running skeleton**:
it opens a window, renders a card-table-green frame, and quits on `Esc` or window close.

## Requirements

- A C++20 compiler (`g++` 11+ / `clang++` 14+)
- CMake 3.21+ and Ninja
- Git (SDL3 is fetched and built from source if it isn't installed system-wide)

SDL3 itself needs X11 and/or Wayland development headers to build from source on Linux.

## Build & run

This project ships [CMake presets](CMakePresets.json), so configure + build is two commands:

```sh
cmake --preset debug        # configure (fetches & builds SDL3 the first time)
cmake --build --preset debug
./build/debug/mao           # run it
```

Release build:

```sh
cmake --preset release
cmake --build --preset release
./build/release/mao
```

> The first configure clones and builds SDL3, so it takes a few minutes. Subsequent
> builds are fast (SDL is cached under `build/<cfg>/_deps`).

## Controls

- `Esc` or closing the window → quit.

## Build types

| Preset    | Flags                                              | Use for         |
|-----------|----------------------------------------------------|-----------------|
| `debug`   | `-O0 -g -Wall -Wextra -Wpedantic` + ASan + UBSan   | development      |
| `release` | optimized (`-O3 -DNDEBUG`)                          | shipping / perf  |

The debug build turns on **AddressSanitizer + UndefinedBehaviorSanitizer** by default —
the primary debugging tool for this project (see `cpp-pipeline-and-debugging.md`). They
catch use-after-free, overflows, and UB at the exact line, and need no extra setup.

The system OpenGL/Mesa driver makes one-time allocations it never frees before exit;
`src/sanitizer_options.cpp` suppresses exactly those frames so `./build/debug/mao` runs
leak-clean while LeakSanitizer still flags real leaks in our own code.

## Headless smoke test

The app accepts `--frames N`: it renders `N` frames then exits cleanly. Combined with
SDL's dummy video driver, this gives a display-free check that init/render/teardown work
(useful in CI):

```sh
SDL_VIDEODRIVER=dummy ./build/debug/mao --frames 3 ; echo "exit: $?"
```

## Tooling

- `compile_commands.json` is generated in the build dir → clangd and `clang-tidy` work
  with zero config. Point your editor at `build/debug/compile_commands.json`.
- `.clang-format` defines the house style: `clang-format -i src/*.cpp src/*.hpp`.

## Layout

```
mao/
├── CMakeLists.txt        # build definition (C++20, warnings, sanitizers, SDL3)
├── CMakePresets.json     # debug / release configure + build presets
├── .clang-format         # code style
├── src/
│   ├── main.cpp              # entry point, arg parsing
│   ├── Game.hpp              # Game + RAII SDL wrappers
│   ├── Game.cpp              # window/renderer setup, main loop
│   └── sanitizer_options.cpp # ASan/LSan suppressions for the GL driver
└── build/                # generated, git-ignored
```

## Next steps

This is just the loop. From here: a `Card`/`Deck` model, texture loading
(`SDL3_image`) and text (`SDL3_ttf`) for rendering cards, then the Mao rules themselves.
