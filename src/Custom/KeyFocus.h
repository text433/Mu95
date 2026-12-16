// KeyFocus.h - CUSTOM_KEY_FOCUS: keyboard only with the game window in the foreground (Custom.h).
//
// The SpiderMu Version.dll swaps the IAT slot 0x0054D368 (user32!GetAsyncKeyState) for its own function,
// which applies to every caller in the binary. The port has no IAT to swap: this header, included by
// stdafx.h after <windows.h>, redirects the name instead - same reach, one point. With the switch off the
// ported functions call the API directly, as the original.
#pragma once

#include "Custom/Custom.h"

#ifdef CUSTOM_KEY_FOCUS

// Same convention as the API (__stdcall, one int). Returns 0 ("key released") when the game window is not
// the foreground one or is minimized; otherwise the API's value.
SHORT WINAPI KeyFocusGetAsyncKeyState(int vKey);

// KeyFocus.cpp undoes this for itself.
#define GetAsyncKeyState KeyFocusGetAsyncKeyState

#endif // CUSTOM_KEY_FOCUS
