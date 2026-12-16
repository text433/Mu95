// TrayMode.cpp - CUSTOM_TRAY_MODE (see TrayMode.h).
//
//   TrayModeWndProc   <- the WM_TRAY_MODE_MESSAGE case of Kayito's CWindow::MyWndProc + the F12 of its
//                        keyboard hook (CController, VK_F12 with GetForegroundWindow() == g_hWnd)
//   TrayModeToggle    <- CWindow::ToggleTrayMode
//   TrayModeShutdown  <- (new: Kayito leaves the icon if the game closes while in the tray)
//   TrayModeNotify    <- CWindow::ShowTrayNotify
//
// Beyond Kayito: the "TaskbarCreated" message puts the icon back after an Explorer restart, and in full
// screen the desktop video mode is restored while the game is in the tray (and the game's mode on return).
#include "stdafx.h"

#include "Custom/Custom.h"

#ifdef CUSTOM_TRAY_MODE

#include <shellapi.h>
#include "Custom/TrayMode.h"
#include "Dev/Dev.h"
#ifdef DEV_WINDOW_MODE
#include "Dev/WinMode.h"
#endif

extern HINSTANCE g_hInst;

static bool g_bTrayIconShown = false;

// "TaskbarCreated": broadcast by Explorer when it (re)starts. The icons of the old taskbar are gone and
// each program must add its own again (Kayito does not handle it: the hidden game had no way back).
static UINT g_uTaskbarCreated = 0;

// Full screen: the desktop mode saved when the window goes to the tray, to return to it on the way back.
static bool    g_bDisplayModeSaved = false;
static DEVMODEA g_DisplayMode;

// <- CWindow::ShowTrayNotify. Tip and balloon title: the window title (Kayito: the server's window
// name); balloon text "I'm Here", 5 s, as in Kayito. Icon: the game icon (resource 101).
// bBalloon = false: the icon again after an Explorer restart, without the balloon.
static void TrayModeNotify(HWND hWnd, bool bShow, bool bBalloon = true)
{
    NOTIFYICONDATAA nid;

    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = hWnd;
    nid.uID = TRAY_MODE_ICON_ID;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | (bBalloon ? NIF_INFO : 0);
    nid.uCallbackMessage = WM_TRAY_MODE_MESSAGE;
    nid.hIcon = LoadIconA(g_hInst, MAKEINTRESOURCEA(101));
    nid.dwInfoFlags = NIIF_INFO;
    nid.uTimeout = 5000;

    char szTitle[64];
    if (GetWindowTextA(hWnd, szTitle, sizeof(szTitle)) == 0)
    {
        lstrcpynA(szTitle, "MU", sizeof(szTitle));
    }
    lstrcpynA(nid.szInfo, "I'm Here", sizeof(nid.szInfo));
    lstrcpynA(nid.szInfoTitle, szTitle, sizeof(nid.szInfoTitle));
    lstrcpynA(nid.szTip, szTitle, sizeof(nid.szTip));

    Shell_NotifyIconA(bShow ? NIM_ADD : NIM_DELETE, &nid);
    g_bTrayIconShown = bShow;
}

// Is the game changing the desktop video mode? Without DEV_WINDOW_MODE always (the original switches it in
// WinMain); with it, only in full screen.
static bool TrayModeIsFullScreen(void)
{
#ifdef DEV_WINDOW_MODE
    return (WinModeIsWindowed() == false);
#else
    return true;
#endif
}

// Hidden in full screen, the desktop would stay in the game's resolution: back to the registry mode,
// keeping the game's mode to restore on the way back.
static void TrayModeLeaveFullScreen(void)
{
    g_bDisplayModeSaved = false;

    if (TrayModeIsFullScreen() == false)
        return;

    memset(&g_DisplayMode, 0, sizeof(g_DisplayMode));
    g_DisplayMode.dmSize = sizeof(g_DisplayMode);

    if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &g_DisplayMode))
    {
        g_bDisplayModeSaved = true;
        ChangeDisplaySettingsA(NULL, 0);
    }
}

static void TrayModeEnterFullScreen(void)
{
    if (g_bDisplayModeSaved)
    {
        g_DisplayMode.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY;
        ChangeDisplaySettingsA(&g_DisplayMode, CDS_FULLSCREEN);
        g_bDisplayModeSaved = false;
    }
}

void TrayModeToggle(HWND hWnd)
{
    if (IsWindowVisible(hWnd) == FALSE)
    {
        TrayModeEnterFullScreen();
        ShowWindow(hWnd, SW_SHOW);
        // Kayito only shows the window; here it is also brought to the front, so the click on the icon
        // gives the keyboard back to the game.
        SetForegroundWindow(hWnd);
        TrayModeNotify(hWnd, false);
    }
    else
    {
        ShowWindow(hWnd, SW_HIDE);
        TrayModeLeaveFullScreen();
        TrayModeNotify(hWnd, true);
    }
}

void TrayModeShutdown(HWND hWnd)
{
    if (g_bTrayIconShown)
    {
        TrayModeNotify(hWnd, false);
    }
}

BOOL TrayModeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
    if (g_uTaskbarCreated == 0)
    {
        g_uTaskbarCreated = RegisterWindowMessageA("TaskbarCreated");
    }

    if (g_uTaskbarCreated != 0 && msg == g_uTaskbarCreated)
    {
        // Explorer restarted: the icon of the hidden game is gone - put it back, otherwise the window has
        // no way to come back.
        if (g_bTrayIconShown)
        {
            TrayModeNotify(hWnd, true, false);
        }
        return FALSE;   // the original goes on (it does not know the message: DefWindowProc)
    }

    switch (msg)
    {
    case WM_KEYDOWN:
        // Kayito: VK_F12 in the keyboard hook, only with the game window in front. Here the message
        // only arrives with the window focused; the autorepeat (bit 30) does not toggle again.
        if (wParam == VK_F12 && (lParam & 0x40000000) == 0)
        {
            TrayModeToggle(hWnd);
            *pResult = 0;
            return TRUE;
        }
        break;

    case WM_TRAY_MODE_MESSAGE:
        // Kayito: WM_LBUTTONDOWN on the icon toggles (shows the window).
        if (lParam == WM_LBUTTONDOWN)
        {
            TrayModeToggle(hWnd);
        }
        *pResult = 0;
        return TRUE;

    case WM_DESTROY:
        TrayModeShutdown(hWnd);
        break;      // the original WM_DESTROY still runs
    }

    return FALSE;
}

#endif // CUSTOM_TRAY_MODE
