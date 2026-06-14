cmake_minimum_required(VERSION 3.21)

project(mao
    VERSION 0.1.0
    DESCRIPTION "Mao - an SDL3 card game"
    LANGUAGES CXX)

# ---- Language standard ------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to a (sanitized) Debug build for single-config generators.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo)
endif()

# Emit compile_commands.json so clangd / clang-tidy work out of the box.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Bake linked-dependency paths into the build-tree RPATH so the executable finds
# the FetchContent-built libSDL3.so without setting LD_LIBRARY_PATH.
set(CMAKE_BUILD_RPATH_USE_LINK_PATH ON)

# ---- Dependency: SDL3 -------------------------------------------------------
# Prefer an installed SDL3; otherwise fetch and build a pinned release so the
# project is reproducible on a machine that has no system SDL.
find_package(SDL3 QUIET CONFIG)
if(NOT SDL3_FOUND)
    message(STATUS "SDL3 not found on system - fetching pinned release via FetchContent")
    include(FetchContent)
    FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.10
        GIT_SHALLOW TRUE)
    set(SDL_SHARED ON  CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(SDL_TEST   OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(SDL3)
endif()

# ---- Executable -------------------------------------------------------------
add_executable(mao
    src/main.cpp
    src/Game.cpp
    src/sanitizer_options.cpp)

target_include_directories(mao PRIVATE src)
target_link_libraries(mao PRIVATE SDL3::SDL3)

# ---- Warnings (all configs) -------------------------------------------------
target_compile_options(mao PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)

# ---- Sanitizers (Debug only) ------------------------------------------------
# ASan + UBSan are this project's primary debugging tool (see
# cpp-pipeline-and-debugging.md). They need -g (Debug supplies it) and matching
# compile + link flags.
target_compile_options(mao PRIVATE
    $<$<AND:$<CONFIG:Debug>,$<CXX_COMPILER_ID:GNU,Clang>>:-fsanitize=address,undefined;-fno-omit-frame-pointer>)
target_link_options(mao PRIVATE
    $<$<AND:$<CONFIG:Debug>,$<CXX_COMPILER_ID:GNU,Clang>>:-fsanitize=address,undefined>)
