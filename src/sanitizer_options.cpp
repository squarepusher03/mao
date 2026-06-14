// Sanitizer runtime configuration.
//
// LeakSanitizer (bundled with AddressSanitizer) flags one-time allocations made
// *inside* the system OpenGL/Mesa driver when SDL creates an accelerated renderer.
// They live in libGLX_mesa / the DRI drivers and are never freed before process
// exit - they are not our leaks (the headless `SDL_VIDEODRIVER=dummy` run is
// leak-clean). We suppress those specific frames so ASan still catches real leaks
// in our own code.
//
// This hook is compiled in only when AddressSanitizer is active. LSan calls the
// weak `__lsan_default_suppressions` symbol automatically at startup, so no
// LSAN_OPTIONS environment variable is needed - `./mao` just runs clean.

#if defined(__SANITIZE_ADDRESS__) // GCC
#define MAO_ASAN_ACTIVE 1
#elif defined(__has_feature) // Clang
#if __has_feature(address_sanitizer)
#define MAO_ASAN_ACTIVE 1
#endif
#endif

#ifdef MAO_ASAN_ACTIVE
extern "C" const char* __lsan_default_suppressions() {
    return "leak:libGLX_mesa\n"
           "leak:libGL.so\n"
           "leak:libGLdispatch\n"
           "leak:swrast_dri\n"
           "leak:_dri.so\n"
           "leak:X11_GL_\n";
}
#endif
