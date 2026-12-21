#pragma once
// Functions of the SDL2 platform layer that are not Win32 API.
#ifdef __cplusplus
extern "C" {
#endif
void MuPlatformInit(void);                       // SDL_Init, data folder; safe to call many times
void MuPlatformGlInit(void);                     // after the GL context exists (gl4es on Android)
void MuPlatformBeforeSwap(void);                 // touch overlay, etc.
const char* MuPlatformDataRoot(void);            // folder with the client files (Data\, Settings.ini ...)
void MuPlatformGetDrawableSize(int* w, int* h);
void MuPlatformGetLogicalSize(int* w, int* h);
void MuPlatformGetViewportRect(int* x, int* y, int* w, int* h);
void MuSocketWouldBlock(int s);
void MuSocketClosed(int s);
void MuPlatformSetCommandLine(const char* s);
int MuPlatformTouchUi(void);
int MuPlatformAttackHeld(int* skill);
int MuPlatformStickHeld(void);                  // phone joystick pushed (walking)           // phone ATTACK button held (skill: right button)                     // 1 on a touch screen: no mouse cursor drawn
#ifdef __cplusplus
}
#endif
