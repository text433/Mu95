// KeyFocus.cpp - CUSTOM_KEY_FOCUS (see KeyFocus.h): keyboard only with the game window in the foreground.
//
//   KeyFocusGetAsyncKeyState  <- KeyFocusGetAsyncKeyState (keyfocus.cpp of the SpiderMu DLL)
//
// Why: the game keys do NOT arrive by message - the client reads them through GetAsyncKeyState, which
// returns the PHYSICAL keyboard state, with or without focus. With the game in the background (minimized,
// in the tray, or another program with focus) it kept opening windows and obeying keys. What arrives by
// message (WM_CHAR of chat) already only reaches the window with focus. The API returns 0 - "key
// released" - when the game window is not the foreground one, and also when it is minimized (a minimized
// window may remain the "foreground" one until another is clicked).
//
// Left out, on purpose: the DLL's KeyFocusInit (reading and swapping the slot) and its DebugLog.

#include "stdafx.h"

#ifdef CUSTOM_KEY_FOCUS

#include "Winmain.h"

// KeyFocus.h (through stdafx.h) redirects the API name to the function below; here the real API is wanted.
#undef GetAsyncKeyState

// The DLL reads the HWND directly from 0x055C5054 (g_hWnd) and calls the original API through the saved
// slot pointer; here, g_hWnd and the API are used directly.
SHORT WINAPI KeyFocusGetAsyncKeyState(int vKey)
{
    HWND hWnd = g_hWnd;

    if (hWnd == NULL || GetForegroundWindow() != hWnd || IsIconic(hWnd))
    {
        return 0;
    }

    return GetAsyncKeyState(vKey);
}

#endif // CUSTOM_KEY_FOCUS
