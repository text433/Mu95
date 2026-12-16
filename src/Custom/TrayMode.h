// TrayMode.h - CUSTOM_TRAY_MODE: F12 hides the window to the system tray.
//
// Modelled on the TrayMode of the Kayito client (Window.cpp, CWindow::
// ToggleTrayMode / ShowTrayNotify). Same behavior: F12 with the game window
// in front hides it and adds the tray icon (with an "I'm Here" balloon); a left click on the icon shows
// the window again and removes the icon. Difference: Kayito sees the F12 through a global low-level
// keyboard hook (SetWindowsHookEx); here it is the WM_KEYDOWN of the window itself - same effect,
// without a hook that antivirus heuristics flag.
#pragma once

#include <windows.h>

// Tray icon id and callback message (Kayito: WM_TRAY_MODE_ICON / WM_TRAY_MODE_MESSAGE, WM_USER + 100 /
// + 101). WM_APP range here: WndProcWz already handles 0x0400 and 0x0401.
#define TRAY_MODE_ICON_ID       1
#define WM_TRAY_MODE_MESSAGE    ( WM_APP + 0x52 )

// <- the WndProc part of Kayito's MyWndProc. Called at the start of WndProcWz: returns TRUE when it
// handled the message (F12, the tray callback); FALSE, the original goes on.
BOOL TrayModeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* pResult);

// <- CWindow::ToggleTrayMode. Hidden -> shows and removes the icon; visible -> hides and adds it.
void TrayModeToggle(HWND hWnd);

// Removes the icon if it is there (on WM_DESTROY, so no orphan icon stays in the tray).
void TrayModeShutdown(HWND hWnd);
