// Platform hooks that are not Win32: GL start-up and the per-frame hook before the buffer swap.
#include <windows.h>
#include <SDL.h>
#include <GL/gl.h>
#include "mu_platform.h"

#ifdef MU_GL4ES
extern "C" void initialize_gl4es(void);
extern "C" void set_getprocaddress(void* (*fn)(const char*));
static void* GetProc(const char* name) { return SDL_GL_GetProcAddress(name); }
#endif

extern "C" void MuPlatformGlInit(void)
{
#ifdef MU_GL4ES
    // gl4es built without its own EGL layer: it takes the GLES functions of SDL's context.
    set_getprocaddress(GetProc);
    initialize_gl4es();
#endif
    SDL_Log("GL: %s / %s / %s", (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER),
            (const char*)glGetString(GL_VERSION));
}

extern "C" void MuPlatformBeforeSwap(void)
{
#ifdef __ANDROID__
    // gl4es batches the immediate-mode drawing; SDL swaps through EGL directly, so flush it first.
    glFlush();
#endif
}
