// WinMode.h - window mode (winmode.h / resolution.h of the DLL). NOT a port: development switch of
// the faithful port, enabled by DEV_WINDOW_MODE (Dev.h). Map of the points in the binary: WinMode.cpp.
#pragma once

// Private message that undoes the maximization done by another program (the DLL's WM_WINMODE_UNMAXIMIZE).
// WM_APP range: the WndProcWz dispatch only handles 0x0400, 0x0401 and 0x2B11.
#define WM_WINMODE_UNMAXIMIZE   ( WM_APP + 0x51 )

// Original values of the PIXELFORMATDESCRIPTOR (CreateOpenglWindowEx 0x0041D1A0): the fallback when the
// driver refuses what the .ini asks for.
#define WINMODE_GL_COLORBITS    16
#define WINMODE_GL_DEPTHBITS    16

// Parts of the ShowWindow of WM_ACTIVATE in the WinMain loop (the DLL's SetBytes at 0x0042142A and
// 0x00421516): in place of SW_MINIMIZE and SW_MAXIMIZE.
#define WINMODE_SW_INACTIVE     SW_SHOWNA       // does nothing visible
#define WINMODE_SW_ACTIVE       SW_RESTORE      // returns to the previous size

// <- WinModeStartWindow (winmode.cpp). In place of StartWindowEx (0x0041D360), at the call point
// of WinMain (0x0041E3B6).
HWND WinModeStartWindow(HINSTANCE hInstance, int nCmdShow);

// <- WinModeCreateOpenglWindow (winmode.cpp). In place of CreateOpenglWindowEx (0x0041D1A0), at the
// call point of WinMain (0x0041E429).
bool WinModeCreateOpenglWindow(void);

// <- WinModeWndProc (winmode.cpp). Called at the start of WndProcWz (0x00414190): returns TRUE when it
// handled the message (WndProcWz returns *pResult and the original does not run); FALSE, the original goes on.
BOOL WinModeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* pResult);

// <- WinModeSetDisplayMode (winmode.cpp). Changes the desktop video mode to the requested resolution,
// with the highest color depth available. Fullscreen only.
bool WinModeSetDisplayMode(int iWidth, int iHeight);

// <- WinModeApply (winmode.cpp). Reapplies style, size and position to an already created window.
void WinModeApply(HWND hWnd);

// ---------------------------------------------------------------------------------------------
// In-game resolution (resolution.h of the DLL) - the caller lives in SpdMu97x (SPD_OPTIONS_MENU).
// ---------------------------------------------------------------------------------------------

#define RES_MAX_ENTRIES         48

struct RESOLUTION_ENTRY
{
    int  iWidth;
    int  iHeight;
    bool bFromMonitor;      // came from EnumDisplaySettings, not from the fixed list
};

// Aspect ratio groups of the resolutions submenu (1% slack: 1366x768 and the monitor's almost-16:9 ones
// go into 16:9; the rest that is neither 4:3 nor 16:9 falls into "others").
enum eResolutionAspect
{
    RES_ASPECT_4_3 = 0,
    RES_ASPECT_16_9,
    RES_ASPECT_OTHER,
    RES_ASPECT_COUNT,
};

// <- WinModeIsWindowed / WinModeIsBorderless (winmode.cpp): the current window mode.
bool WinModeIsWindowed(void);
bool WinModeIsBorderless(void);

// In place of the SetCursorPos of the NPC / shop / trade windows: the cursor is not moved (see WinMode.cpp).
void WinModeSetCursorPos(int x, int y);

// <- ResolutionChangeState (resolution.cpp). Changes resolution and/or mode in game.
void ResolutionChangeState(bool bWindowMode, bool bBorderless, int iIndex);

// <- ResolutionReloadFonts (resolution.cpp). Recreates the three fonts for the current FontHeight.
void ResolutionReloadFonts(void);

// <- ResolutionSave (resolution.cpp). Writes resolution and mode to Settings.ini.
void ResolutionSave(void);

// <- ResolutionSetFontHeight (resolution.cpp). Sets the font (0 = automatic), recreates and saves.
void ResolutionSetFontHeight(int iHeight);

// <- ResolutionGetCount / GetCurrent / GetEntry / GetAspect (resolution.cpp).
int  ResolutionGetCount(void);
int  ResolutionGetCurrent(void);
bool ResolutionGetEntry(int iIndex, RESOLUTION_ENTRY* pEntry);
int  ResolutionGetAspect(int iIndex);
