// WinMode.cpp - window mode (winmode.cpp / resolution.cpp / settings.h of the SpiderMu DLL). NOT a
// port: development switch of the faithful port, enabled by DEV_WINDOW_MODE (Dev.h). Compiles empty without it.
//
// The logic is that of the Version.dll (GS\SPD_Client), already measured in game; what there is a byte patch
// of main.exe became `#ifdef DEV_WINDOW_MODE` at the equivalent point of the port:
//
//   Point in the binary                Original                           Here
//   0x0041D360 StartWindowEx        WS_POPUP topmost, no icon       WinModeStartWindow (WinMain
//                                                                      calls this one instead)
//   0x0041D1A0 CreateOpenglWindowEx fixed 16/16 pixel format             WinModeCreateOpenglWindow
//   0x0041E362-0x0041E37F (WinMain) ChangeDisplaySettings 16 bits     does not run; full screen changes the
//                                                                      mode in WinModeStartWindow
//   0x0041E4D3-0x0041E54C (WinMain) FontHeight by width (4 cases) does not run; FontHeight written
//                                                                      in WinModeApplyResolution
//   0x004211CE-0x004211E1 (WinMain) PostMessage(WM_CLOSE) inactive     does not run
//   0x0042142A (WinMain)            ShowWindow(SW_MINIMIZE) inactive   SW_SHOWNA
//   0x00421516 (WinMain)            ShowWindow(SW_MAXIMIZE) on return SW_RESTORE
//   0x00414190 WndProcWz            -                                  WinModeWndProc at the start
//
// The DLL installs WinModeWndProc as the class lpfnWndProc and calls the original with CallWindowProc;
// here there is no subclass: WndProcWz calls WinModeWndProc first and, if it handled it, returns
// its result.
//
// Functions (which DLL function each one comes from):
//   WinModeLoadSettings          <- WinModeInit (winmode.cpp) + ResolutionInit (resolution.cpp),
//                                   only the .ini reading
//   WinModeCalcFontHeight        <- ResolutionCalcFontHeight (resolution.cpp)
//   WinModeApplyResolution       <- ResolutionApplyStartup + ResolutionWriteGlobals (resolution.cpp)
//   WinModeRestoreFromMinimized  <- WinModeRestoreFromMinimized
//   WinModeScheduleUnmaximize    <- WinModeScheduleUnmaximize
//   WinModeUnmaximize            <- WinModeUnmaximize
//   WinModeWndProc               <- WinModeWndProc
//   WinModeSetDisplayMode        <- WinModeSetDisplayMode
//   WinModeLoadIcon              <- WinModeLoadIcon
//   WinModeStartWindow           <- WinModeStartWindow
//   WinModeGlError               <- WinModeGlError
//   WinModeFillPixelFormat       <- WinModeFillPixelFormat
//   WinModeCreateOpenglWindow    <- WinModeCreateOpenglWindow
//   WinModeApply                 <- WinModeApply
//
// Binary globals it touches: WindowWidth/WindowHeight 0x0055C4EC/F0, g_fScreenRate_x/y
// 0x055C4BC0/C4, FontHeight 0x082773E8, g_hWnd 0x055C5054, g_hDC 0x055C505C, g_hRC 0x055C5060,
// GlobalText[4] 0x0822953C (text of the OpenGL error MessageBox).
// Binary functions it calls: KillGLWindowEx 0x004122B0, ResetViewportAndProjection 0x0050D2D0
// (ZzzOpenglUtil.cpp).
//
// Left out here, on purpose:
//   - the DLL's temporary diagnostics (WINMODE_CLOSE_DIAG, WINMODE_KILLGL_DIAG);
//   - the icon embedded in the DLL (IDI_SPIDERMU): only the lookup of ID 101 in the executable itself
//     remains - main97d.rc puts the original icon group there (src/main.ico); without it, IDI_APPLICATION;
//   - of the resolution, the initialization and, at the end of the file, the resolution list and the in-game switch
//     through the options menu (ResolutionChangeState, ResolutionReloadFonts, ResolutionSave,
//     ResolutionSetFontHeight; caller lives in SpdMu97x, SPD_OPTIONS_MENU). The
//     item sheet fix (RES_PATCH_HELP_*) went into RenderHelpWindow (0x004BED70,
//     ZzzInterface.cpp), under this same DEV_WINDOW_MODE;
//   - what the DLL's WinModeWndProc does for other customizations (music shutdown, 3D camera, account
//     startup): they live in SpdMu97x.
//
// Constants: 0x2B = CS_VREDRAW|CS_HREDRAW|CS_DBLCLKS|CS_OWNDC (the original's class); 101 = ID of the
// only RT_GROUP_ICON of the original main.exe (the original asks for "IDI_ICON1" by name, with hInstance
// NULL, and never finds it).

#include "stdafx.h"
#include "Dev/Dev.h"

#ifdef DEV_WINDOW_MODE

#include "Utilities/Log/ErrorReport.h"
#include "Winmain.h"
#include "Dev/WinMode.h"

#define WINMODE_INI                 DEV_SETTINGS_INI
#define WINMODE_CLASS_NAME          "MU"
#define WINMODE_ICON_ID             101

// Limits of the .ini font override ([Window] FontHeight; 0 = automatic by width).
#define WINMODE_FONT_MIN            8
#define WINMODE_FONT_MAX            32

#define WINMODE_UNMAXIMIZE_LOG_MAX  20      // log lines per session; then, silence

// DLL defaults when there is no Settings.ini.
static bool g_bWindowMode   = true;
static bool g_bBorderless   = false;

static int  g_iColorBits    = 32;
static int  g_iDepthBits    = WINMODE_GL_DEPTHBITS;
static int  g_iStencilBits  = 0;

// .ini choice ([Window] Width/Height); 0 = keep the one OpenInitFile set from the registry.
// The resolution list of the options menu (resolution.cpp) and the index of the current one.
static RESOLUTION_ENTRY g_ResList[RES_MAX_ENTRIES];
static int              g_iResListCount = 0;
static int              g_iResCurrent   = -1;

static void ResolutionBuildList(void);
static int  ResolutionIndexOf(int iWidth, int iHeight);

static int  g_iIniWidth     = 0;
static int  g_iIniHeight    = 0;

// 0 = automatic font height (WinModeCalcFontHeight).
static int  g_iFontOverride = 0;

static bool g_bWasMinimized         = false;
static bool g_bUnmaximizePending    = false;
static int  g_iUnmaximizeCount      = 0;

// <- WinModeInit (winmode.cpp) + ResolutionInit (resolution.cpp), only the .ini reading. The DLL reads
// in Init(), before WinMain; here, at the start of WinModeStartWindow, which is the first point that
// uses any of these values.
static void WinModeLoadSettings(void)
{
    g_bWindowMode = (GetPrivateProfileIntA("Window", "WindowMode", 1, WINMODE_INI) != 0);
    g_bBorderless = (GetPrivateProfileIntA("Window", "Borderless", 0, WINMODE_INI) != 0);

    g_iColorBits   = GetPrivateProfileIntA("OpenGL", "ColorBits",   32, WINMODE_INI);
    g_iDepthBits   = GetPrivateProfileIntA("OpenGL", "DepthBits",   WINMODE_GL_DEPTHBITS, WINMODE_INI);
    g_iStencilBits = GetPrivateProfileIntA("OpenGL", "StencilBits", 0, WINMODE_INI);

    // cColorBits and cDepthBits are BYTE in PIXELFORMATDESCRIPTOR.
    if (g_iColorBits   < 8 || g_iColorBits   > 32) g_iColorBits   = WINMODE_GL_COLORBITS;
    if (g_iDepthBits   < 0 || g_iDepthBits   > 32) g_iDepthBits   = WINMODE_GL_DEPTHBITS;
    if (g_iStencilBits < 0 || g_iStencilBits > 32) g_iStencilBits = 0;

    g_iFontOverride = GetPrivateProfileIntA("Window", "FontHeight", 0, WINMODE_INI);

    if (g_iFontOverride != 0 && (g_iFontOverride < WINMODE_FONT_MIN || g_iFontOverride > WINMODE_FONT_MAX))
        g_iFontOverride = 0;

    // The choice is saved as width and height, not as an index.
    g_iIniWidth  = GetPrivateProfileIntA("Window", "Width",  0, WINMODE_INI);
    g_iIniHeight = GetPrivateProfileIntA("Window", "Height", 0, WINMODE_INI);

#ifdef CUSTOM_FIX_SETTINGS_RANGE
    // CUSTOM (CUSTOM_FIX_SETTINGS_RANGE): Width / Height outside 320x240 .. 7680x4320 are ignored (as if absent):
    // huge values overflow the size of the screenshot buffer (SaveScreen). Audit C14. SECURITY FIX (2026-12-03).
    if (g_iIniWidth < 320 || g_iIniWidth > 7680 || g_iIniHeight < 240 || g_iIniHeight > 4320)
    {
        if (g_iIniWidth != 0 || g_iIniHeight != 0)
            g_ErrorReport.Write("> [DEV_WINDOW_MODE] Settings.ini %dx%d out of range, ignored.\r\n", g_iIniWidth, g_iIniHeight);
        g_iIniWidth  = 0;
        g_iIniHeight = 0;
    }
#endif

    // <- ResolutionInit (resolution.cpp): the resolution list of the options menu.
    ResolutionBuildList();

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] mode=%s borderless=%d ini=%dx%d gl=%d/%d/%d font=%d.\r\n",
        (g_bWindowMode ? "window" : "full screen"), (int)g_bBorderless, g_iIniWidth, g_iIniHeight,
        g_iColorBits, g_iDepthBits, g_iStencilBits, g_iFontOverride);
}

// <- ResolutionCalcFontHeight (resolution.cpp). The original picks 12/13/14/15 for 640/800/1024/
// 1280 and nothing at other widths; the DLL uses the line through 640->12 and 1280->15, from 12 to 24.
static int WinModeCalcFontHeight(int iWidth)
{
    if (g_iFontOverride > 0)
        return g_iFontOverride;

    int iHeight = 12 + (((iWidth - 640) * 3) / 640);

    if (iHeight < 12) iHeight = 12;
    if (iHeight > 24) iHeight = 24;

    return iHeight;
}

// <- ResolutionApplyStartup + ResolutionWriteGlobals (resolution.cpp). Must run AFTER the
// OpenInitFile (0x0041D550), which writes WindowWidth/WindowHeight and the rates by the registry index:
// the .ini goes on top of that. Without Width/Height in the .ini, what OpenInitFile set remains.
static void WinModeApplyResolution(void)
{
    int iWidth  = g_iIniWidth;
    int iHeight = g_iIniHeight;

    if (iWidth <= 0 || iHeight <= 0)
    {
        iWidth  = WindowWidth;
        iHeight = WindowHeight;
    }

    if (iWidth <= 0 || iHeight <= 0)
    {
        iWidth  = 1024;
        iHeight = 768;
    }

    // <- ResolutionApplyStartup (resolution.cpp): the index of the resolution in the list (the menu marks it).
    g_iResCurrent = ResolutionIndexOf(iWidth, iHeight);

    WindowWidth  = iWidth;
    WindowHeight = iHeight;

    // The same two factors as OpenInitFile: they are what makes the interface follow the screen.
    g_fScreenRate_x = (float)iWidth  / 640.0f;
    g_fScreenRate_y = (float)iHeight / 480.0f;

    // Always writes: the FontHeight switch of WinMain does not run with DEV_WINDOW_MODE.
    FontHeight = WinModeCalcFontHeight(iWidth);

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] resolution %dx%d, FontHeight %d.\r\n",
        WindowWidth, WindowHeight, FontHeight);
}

// <- WinModeRestoreFromMinimized (winmode.cpp). The original closed itself on minimizing, so nothing in its
// path reasserts the OpenGL context or redoes the viewport on return. Here the context becomes
// current again and ResetViewportAndProjection (0x0050D2D0) redoes glViewport + projections reading
// WindowWidth/WindowHeight.
static void WinModeRestoreFromMinimized(void)
{
    BOOL bCurrent = FALSE;

    if (g_hDC != NULL && g_hRC != NULL)
    {
        // Harmless if the context is already current.
        bCurrent = wglMakeCurrent(g_hDC, g_hRC);
    }

    ResetViewportAndProjection();

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] back from minimized: wglMakeCurrent=%d, viewport redone (%dx%d).\r\n",
        (int)bCurrent, WindowWidth, WindowHeight);
}

// <- WinModeScheduleUnmaximize (winmode.cpp). The SW_RESTORE is posted, not called right there: the
// messages arrive in the middle of the SetWindowPos of whoever maximized.
static void WinModeScheduleUnmaximize(HWND hWnd)
{
    if (g_bUnmaximizePending)
        return;

    g_bUnmaximizePending = true;
    PostMessageA(hWnd, WM_WINMODE_UNMAXIMIZE, 0, 0);
}

// <- WinModeUnmaximize (winmode.cpp). The window must never stay maximized, in any mode (measured
// by the DLL: another program maximized the window and the game drew in a corner, the rest black).
static void WinModeUnmaximize(HWND hWnd)
{
    g_bUnmaximizePending = false;

    if (IsZoomed(hWnd) == FALSE)
        return;

    ShowWindow(hWnd, SW_RESTORE);

    // SW_RESTORE goes back to the "normal" position stored by Windows; if it has changed, the
    // geometry of the current resolution is reapplied.
    RECT rc;
    GetClientRect(hWnd, &rc);

    bool bReapplied = false;

    if (IsIconic(hWnd) == FALSE && (rc.right != WindowWidth || rc.bottom != WindowHeight))
    {
        WinModeApply(hWnd);
        bReapplied = true;
    }

    g_iUnmaximizeCount++;

    if (g_iUnmaximizeCount <= WINMODE_UNMAXIMIZE_LOG_MAX)
    {
        g_ErrorReport.Write("> [DEV_WINDOW_MODE] window maximized by another program - undone (%d), client %dx%d%s.\r\n",
            g_iUnmaximizeCount, rc.right, rc.bottom, (bReapplied ? ", geometria reaplicada" : ""));
    }
}

// <- WinModeWndProc (winmode.cpp). Called at the start of WndProcWz (0x00414190). Swallows the
// messages that end the game on minimizing or losing focus; the rest goes on to the original.
BOOL WinModeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
    switch (msg)
    {
    case WM_SIZE:
        // Swallowed: in the original SIZE_MINIMIZED sends SendHackingChecked(5, 0) and swaps the key
        // (which led to a disconnect on minimizing). Before it, the return from minimized.
        if (wParam == SIZE_MINIMIZED)
        {
            g_bWasMinimized = true;
        }
        else if (g_bWasMinimized)
        {
            g_bWasMinimized = false;
            WinModeRestoreFromMinimized();
        }

        // Layer 2 of the un-maximize (safety net; layer 1 does not act while minimized).
        if (wParam == SIZE_MAXIMIZED)
        {
            WinModeScheduleUnmaximize(hWnd);
        }

        *pResult = 0;
        return TRUE;

    case WM_WINDOWPOSCHANGING:
        {
            // Layer 1: locks size and position before the maximization happens. Off with the
            // window minimized: locking there would leave it stuck at -32000,-32000.
            WINDOWPOS* pPos = (WINDOWPOS*)lParam;

            if (pPos != NULL && (pPos->flags & SWP_NOSIZE) == 0
                && IsZoomed(hWnd) && g_bWasMinimized == false)
            {
                pPos->flags |= (SWP_NOSIZE | SWP_NOMOVE);
                WinModeScheduleUnmaximize(hWnd);
            }
        }
        // Goes on to the original.
        return FALSE;

    case WM_WINMODE_UNMAXIMIZE:
        WinModeUnmaximize(hWnd);
        *pResult = 0;
        return TRUE;

    case WM_NPROTECT_EXIT_TWO:
        // The original sends SendHackingChecked(4, 0), turns on WINDOWMINIMIZED_TIMER and opens the GameGuard
        // warning: it is the message that ends the game on minimizing or losing focus.
        g_ErrorReport.Write("> [DEV_WINDOW_MODE] WM_NPROTECT_EXIT_TWO (0x%04X) swallowed.\r\n", msg);
        *pResult = 0;
        return TRUE;

    case WM_TIMER:
        // The original closes the window (PostMessage(WM_CLOSE)) on WINDOWMINIMIZED_TIMER.
        if (wParam == WINDOWMINIMIZED_TIMER)
        {
            *pResult = 0;
            return TRUE;
        }
        return FALSE;
    }

    return FALSE;
}

// <- WinModeSetDisplayMode (winmode.cpp). Looks for a video mode with the requested resolution and the highest
// color depth available, and applies it. Replaces the WinMain block at 0x0041E362, which only
// accepts 16 bits.
bool WinModeSetDisplayMode(int iWidth, int iHeight)
{
    DEVMODEA dm;
    DEVMODEA dmBest;
    DWORD dwBestBpp = 0;
    bool bFound = false;

    memset(&dmBest, 0, sizeof(dmBest));

    for (int iMode = 0; ; iMode++)
    {
        memset(&dm, 0, sizeof(dm));
        dm.dmSize = sizeof(dm);

        if (EnumDisplaySettingsA(NULL, iMode, &dm) == FALSE)
            break;

        if ((int)dm.dmPelsWidth != iWidth || (int)dm.dmPelsHeight != iHeight)
            continue;

        if (dm.dmBitsPerPel >= dwBestBpp)
        {
            dwBestBpp = dm.dmBitsPerPel;
            dmBest = dm;
            bFound = true;
        }
    }

    if (bFound == false)
    {
        g_ErrorReport.Write("> [DEV_WINDOW_MODE] no %dx%d video mode available.\r\n", iWidth, iHeight);
        return false;
    }

    LONG lResult = ChangeDisplaySettingsA(&dmBest, 0);

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] video mode %dx%d %dbpp -> ChangeDisplaySettings %d.\r\n",
        iWidth, iHeight, (int)dwBestBpp, (int)lResult);

    return (lResult == DISP_CHANGE_SUCCESSFUL);
}

// <- WinModeLoadIcon (winmode.cpp), without the first step (the icon embedded in the DLL). Asks for the icon
// group by ID 101 in the executable itself - where the original main.exe has it, and where main97d.rc
// puts it in the port. Without the resource both calls return NULL, as in the DLL.
static HICON WinModeLoadIcon(HINSTANCE hInstance, int cx, int cy)
{
    // What it must not do is repeat the original's NULL, which searches among the system icons.
    if (hInstance == NULL)
        hInstance = GetModuleHandleA(NULL);

    HICON hIcon = (HICON)LoadImageA(hInstance, MAKEINTRESOURCEA(WINMODE_ICON_ID), IMAGE_ICON, cx, cy, LR_DEFAULTCOLOR);

    if (hIcon == NULL)
        hIcon = LoadIconA(hInstance, MAKEINTRESOURCEA(WINMODE_ICON_ID));

    return hIcon;
}

// <- WinModeStartWindow (winmode.cpp). In place of StartWindowEx (0x0041D360): the window is born already
// with the style, size and position of the chosen mode. nCmdShow is not read (as in the original).
HWND WinModeStartWindow(HINSTANCE hInstance, int nCmdShow)
{
    WinModeLoadSettings();

    // Here, and not earlier: OpenInitFile has just written WindowWidth/WindowHeight from the registry.
    WinModeApplyResolution();

    int iWidth  = WindowWidth;
    int iHeight = WindowHeight;

    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));

    wc.style         = CS_OWNDC | CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;     // 0x2B, the original's
    wc.lpfnWndProc   = WndProcWz;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInstance;
    wc.hIcon         = WinModeLoadIcon(hInstance, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON));
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszMenuName  = NULL;
    wc.lpszClassName = WINMODE_CLASS_NAME;

    if (wc.hIcon == NULL)
        wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);

    RegisterClassA(&wc);

    HWND hWnd = NULL;

    if (g_bWindowMode)
    {
        DWORD dwStyle = (g_bBorderless)
            ? (WS_POPUP | WS_VISIBLE)
            : (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE);

        DWORD dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;

        // The client area must match what OpenGL draws: the window grows to accommodate
        // border and title.
        RECT rc;
        rc.left = 0; rc.top = 0; rc.right = iWidth; rc.bottom = iHeight;
        AdjustWindowRectEx(&rc, dwStyle, FALSE, dwExStyle);

        int iOuterW = rc.right  - rc.left;
        int iOuterH = rc.bottom - rc.top;

        int iPosX = (GetSystemMetrics(SM_CXSCREEN) - iOuterW) / 2;
        int iPosY = (GetSystemMetrics(SM_CYSCREEN) - iOuterH) / 2;

        if (iPosX < 0) iPosX = 0;
        if (iPosY < 0) iPosY = 0;

        hWnd = CreateWindowExA(dwExStyle, WINMODE_CLASS_NAME, WINMODE_CLASS_NAME,
            dwStyle, iPosX, iPosY, iOuterW, iOuterH, NULL, NULL, hInstance, NULL);
    }
    else
    {
        WinModeSetDisplayMode(iWidth, iHeight);

        hWnd = CreateWindowExA(WS_EX_APPWINDOW, WINMODE_CLASS_NAME, WINMODE_CLASS_NAME,
            WS_POPUP | WS_VISIBLE, 0, 0, iWidth, iHeight, NULL, NULL, hInstance, NULL);
    }

    // The WNDCLASSA has no hIconSm: with WM_SETICON each size comes from the right bitmap of the group.
    if (hWnd != NULL)
    {
        HICON hIconBig   = WinModeLoadIcon(hInstance, GetSystemMetrics(SM_CXICON),   GetSystemMetrics(SM_CYICON));
        HICON hIconSmall = WinModeLoadIcon(hInstance, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON));

        if (hIconBig   != NULL) SendMessageA(hWnd, WM_SETICON, ICON_BIG,   (LPARAM)hIconBig);
        if (hIconSmall != NULL) SendMessageA(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hIconSmall);
    }

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] window: mode=%s borderless=%d %dx%d hWnd=%08X.\r\n",
        (g_bWindowMode ? "window" : "full screen"), (int)g_bBorderless, iWidth, iHeight, (DWORD)hWnd);

    return hWnd;
}

// <- WinModeGlError (winmode.cpp). The same failure path as the original: log, KillGLWindowEx and the
// MessageBox with GlobalText[4].
static bool WinModeGlError(const char* lpszLog, const char* lpszCaption)
{
    g_ErrorReport.Write("%s", lpszLog);

    KillGLWindowEx();

    MessageBox(NULL, GlobalText[4], lpszCaption, MB_OK | MB_ICONEXCLAMATION);

    return false;
}

// <- WinModeFillPixelFormat (winmode.cpp).
static void WinModeFillPixelFormat(PIXELFORMATDESCRIPTOR* pPfd, int iColorBits, int iDepthBits, int iStencilBits)
{
    memset(pPfd, 0, sizeof(PIXELFORMATDESCRIPTOR));

    pPfd->nSize        = sizeof(PIXELFORMATDESCRIPTOR);
    pPfd->nVersion     = 1;
    pPfd->dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pPfd->iPixelType   = PFD_TYPE_RGBA;
    pPfd->cColorBits   = (BYTE)iColorBits;
    pPfd->cDepthBits   = (BYTE)iDepthBits;
    pPfd->cStencilBits = (BYTE)iStencilBits;
    pPfd->iLayerType   = PFD_MAIN_PLANE;
}

// <- WinModeCreateOpenglWindow (winmode.cpp). In place of CreateOpenglWindowEx (0x0041D1A0), which
// always asks for 16 bits of color and 16 of depth (on current Windows, almost always a
// software format). The bits come from the .ini; if the driver refuses, it falls back to the original's 16/16. The rest is the
// same sequence as the original, saving g_hDC / g_hRC and with the same error messages.
bool WinModeCreateOpenglWindow(void)
{
    // The original saves the return of GetDC before testing it.
    g_hDC = GetDC(g_hWnd);

    if (g_hDC == NULL)
        return WinModeGlError("OpenGL Get DC Error\r\n", "OpenGL Get DC Error.");

    PIXELFORMATDESCRIPTOR pfd;
    WinModeFillPixelFormat(&pfd, g_iColorBits, g_iDepthBits, g_iStencilBits);

    int iFormat = ChoosePixelFormat(g_hDC, &pfd);

    if (iFormat == 0 && (g_iColorBits != WINMODE_GL_COLORBITS || g_iDepthBits != WINMODE_GL_DEPTHBITS || g_iStencilBits != 0))
    {
        g_ErrorReport.Write("> [DEV_WINDOW_MODE] pixel format %d/%d/%d refused, trying %d/%d like the original.\r\n",
            g_iColorBits, g_iDepthBits, g_iStencilBits, WINMODE_GL_COLORBITS, WINMODE_GL_DEPTHBITS);

        WinModeFillPixelFormat(&pfd, WINMODE_GL_COLORBITS, WINMODE_GL_DEPTHBITS, 0);
        iFormat = ChoosePixelFormat(g_hDC, &pfd);
    }

    if (iFormat == 0)
        return WinModeGlError("OpenGL Choose Pixel Format Error\r\n", "OpenGL Choose Pixel Format Error.");

    if (SetPixelFormat(g_hDC, iFormat, &pfd) == FALSE)
        return WinModeGlError("OpenGL Set Pixel Format Error\r\n", "OpenGL Set Pixel Format Error.");

    g_hRC = wglCreateContext(g_hDC);

    if (g_hRC == NULL)
        return WinModeGlError("OpenGL Create Context Error\r\n", "OpenGL Create Context Error.");

    if (wglMakeCurrent(g_hDC, g_hRC) == FALSE)
        return WinModeGlError("OpenGL Make Current Error\r\n", "OpenGL Make Current Error.");

    // ChoosePixelFormat approximates: the format delivered may not be the one requested.
    PIXELFORMATDESCRIPTOR pfdReal;
    memset(&pfdReal, 0, sizeof(pfdReal));
    pfdReal.nSize = sizeof(pfdReal);
    DescribePixelFormat(g_hDC, iFormat, sizeof(pfdReal), &pfdReal);

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] pixel format %d - color %d, z %d, stencil %d bits (requested %d/%d/%d).\r\n",
        iFormat, pfdReal.cColorBits, pfdReal.cDepthBits, pfdReal.cStencilBits,
        g_iColorBits, g_iDepthBits, g_iStencilBits);

    ShowWindow(g_hWnd, SW_SHOW);
    SetForegroundWindow(g_hWnd);
    SetFocus(g_hWnd);

    return true;
}

// <- WinModeApply (winmode.cpp). Reapplies style, size and position to an already created window (here
// only WinModeUnmaximize uses it: the in-game mode switch was left out).
void WinModeApply(HWND hWnd)
{
    if (hWnd == NULL || IsWindow(hWnd) == FALSE)
        return;

    int iWidth  = WindowWidth;
    int iHeight = WindowHeight;

    if (iWidth <= 0 || iHeight <= 0)
        return;

    DWORD dwStyle;
    DWORD dwExStyle;

    if (g_bWindowMode)
    {
        dwStyle = (g_bBorderless)
            ? (WS_POPUP | WS_VISIBLE)
            : (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE);

        dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;
    }
    else
    {
        // Full screen: WS_POPUP without title, the same window that WinModeStartWindow creates.
        dwStyle   = WS_POPUP | WS_VISIBLE;
        dwExStyle = WS_EX_APPWINDOW;
    }

    SetWindowLongA(hWnd, GWL_STYLE,   dwStyle);
    SetWindowLongA(hWnd, GWL_EXSTYLE, dwExStyle);

    RECT rc;
    rc.left = 0; rc.top = 0; rc.right = iWidth; rc.bottom = iHeight;
    AdjustWindowRectEx(&rc, dwStyle, FALSE, dwExStyle);

    int iOuterW = rc.right  - rc.left;
    int iOuterH = rc.bottom - rc.top;

    int iPosX = (GetSystemMetrics(SM_CXSCREEN) - iOuterW) / 2;
    int iPosY = (GetSystemMetrics(SM_CYSCREEN) - iOuterH) / 2;

    if (iPosX < 0) iPosX = 0;
    if (iPosY < 0) iPosY = 0;

    SetWindowPos(hWnd, HWND_NOTOPMOST, iPosX, iPosY, iOuterW, iOuterH, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
}

// ---------------------------------------------------------------------------------------------
// In-game resolution (resolution.cpp of the DLL): the list, the resolution / mode and font switch
// through the options menu (caller lives in SpdMu97x, SPD_OPTIONS_MENU). The initialization
// (ResolutionInit / ResolutionApplyStartup) is WinModeLoadSettings / WinModeApplyResolution above.
// ---------------------------------------------------------------------------------------------

// <- g_FixedList (resolution.cpp): the eight from the 97k, in the same order. The first four are 4:3 and
// existed in the original; the others are the widescreen ones that 0.97d never offered.
static const RESOLUTION_ENTRY g_FixedList[] =
{
    {  640,  480, false },
    {  800,  600, false },
    { 1024,  768, false },
    { 1280,  960, false },
    { 1280,  720, false },
    { 1366,  768, false },
    { 1600,  900, false },
    { 1920, 1080, false },
};

#define RES_FIXED_COUNT     (sizeof(g_FixedList) / sizeof(g_FixedList[0]))

// <- ResolutionAlreadyListed (resolution.cpp).
static bool ResolutionAlreadyListed(int iWidth, int iHeight)
{
    for (int i = 0; i < g_iResListCount; i++)
    {
        if (g_ResList[i].iWidth == iWidth && g_ResList[i].iHeight == iHeight)
            return true;
    }

    return false;
}

// <- ResolutionAdd (resolution.cpp).
static void ResolutionAdd(int iWidth, int iHeight, bool bFromMonitor)
{
    if (g_iResListCount >= RES_MAX_ENTRIES)
        return;

    if (ResolutionAlreadyListed(iWidth, iHeight))
        return;

    g_ResList[g_iResListCount].iWidth       = iWidth;
    g_ResList[g_iResListCount].iHeight      = iHeight;
    g_ResList[g_iResListCount].bFromMonitor = bFromMonitor;

    g_iResListCount++;
}

// <- ResolutionAddFromMonitor (resolution.cpp). EnumDisplaySettings repeats each resolution per
// color depth and frequency: the deduplication in ResolutionAdd does the job.
static void ResolutionAddFromMonitor(void)
{
    DEVMODEA dm;

    for (int iMode = 0; ; iMode++)
    {
        memset(&dm, 0, sizeof(dm));
        dm.dmSize = sizeof(dm);

        if (EnumDisplaySettingsA(NULL, iMode, &dm) == FALSE)
            break;

        // Below 640x480 the interface does not fit (it is positioned in a 640x480 rectangle).
        if ((int)dm.dmPelsWidth < 640 || (int)dm.dmPelsHeight < 480)
            continue;

        ResolutionAdd((int)dm.dmPelsWidth, (int)dm.dmPelsHeight, true);
    }
}

// <- ResolutionBuildList (resolution.cpp).
static void ResolutionBuildList(void)
{
    g_iResListCount = 0;

    for (int i = 0; i < (int)RES_FIXED_COUNT; i++)
    {
        ResolutionAdd(g_FixedList[i].iWidth, g_FixedList[i].iHeight, false);
    }

    ResolutionAddFromMonitor();
}

// <- ResolutionIndexOf (resolution.cpp). The index of the resolution in the list, adding it if it is not
// there yet (monitor changed, or an old .ini choice).
static int ResolutionIndexOf(int iWidth, int iHeight)
{
    for (int i = 0; i < g_iResListCount; i++)
    {
        if (g_ResList[i].iWidth == iWidth && g_ResList[i].iHeight == iHeight)
            return i;
    }

    ResolutionAdd(iWidth, iHeight, true);

    for (int i = 0; i < g_iResListCount; i++)
    {
        if (g_ResList[i].iWidth == iWidth && g_ResList[i].iHeight == iHeight)
            return i;
    }

    return -1;
}

// <- ResolutionWriteGlobals (resolution.cpp). WindowWidth/Height, the two interface factors (the
// computation of OpenInitFile) and FontHeight.
static void ResolutionWriteGlobals(int iWidth, int iHeight)
{
    WindowWidth  = iWidth;
    WindowHeight = iHeight;

    g_fScreenRate_x = (float)iWidth  / 640.0f;
    g_fScreenRate_y = (float)iHeight / 480.0f;

    FontHeight = WinModeCalcFontHeight(iWidth);
}

// <- ResolutionCreateFont (resolution.cpp). The same CreateFont arguments as WinMain
// (0x0041E558 onward): face name and charset of the original, NONANTIALIASED quality. The DLL reads the
// IAT slot of CreateFontA; here it is a direct call.
static HFONT ResolutionCreateFont(int iHeight, int iWeight)
{
    return CreateFont(iHeight, 0, 0, 0, iWeight, 0, 0, 0, g_dwFontCharSet, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        GlobalText[0][0] ? GlobalText[0] : NULL);
}

// <- ResolutionReplaceFont (resolution.cpp). Creates the new font, swaps the global and only then deletes the
// old one (the measuring DC may have the old one selected, and DeleteObject would fail silently).
static void ResolutionReplaceFont(HFONT* pFont, int iHeight, int iWeight)
{
    HFONT hNew = ResolutionCreateFont(iHeight, iWeight);

    if (hNew == NULL)
    {
        g_ErrorReport.Write("> [DEV_WINDOW_MODE] CreateFont failed (height %d, weight %d).\r\n", iHeight, iWeight);
        return;
    }

    HFONT hOld = *pFont;

    *pFont = hNew;

    if (hOld != NULL)
    {
        if (g_hTextMeasureDC != NULL)
            SelectObject(g_hTextMeasureDC, hNew);

        DeleteObject(hOld);
    }
}

// <- ResolutionReloadFonts (resolution.cpp). Recreates the three fonts for the current FontHeight:
// nHeight FontHeight-1 in the first two and double in the third (0x0041E58A, 0x0041E5CB, 0x0041E60C).
void ResolutionReloadFonts(void)
{
    int iBase = FontHeight - 1;

    ResolutionReplaceFont(&g_hFontNormal, iBase,     FW_NORMAL);
    ResolutionReplaceFont(&g_hFontBold,   iBase,     FW_BOLD);
    ResolutionReplaceFont(&g_hFontBig,    iBase * 2, FW_BOLD);

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] fonts recreated: FontHeight %d (nHeight %d / %d).\r\n",
        FontHeight, iBase, iBase * 2);
}

// <- ResolutionSave (resolution.cpp).
void ResolutionSave(void)
{
    char szText[32];

    if (g_iResCurrent >= 0 && g_iResCurrent < g_iResListCount)
    {
        wsprintfA(szText, "%d", g_ResList[g_iResCurrent].iWidth);
        WritePrivateProfileStringA("Window", "Width", szText, WINMODE_INI);

        wsprintfA(szText, "%d", g_ResList[g_iResCurrent].iHeight);
        WritePrivateProfileStringA("Window", "Height", szText, WINMODE_INI);
    }

    wsprintfA(szText, "%d", (g_bWindowMode ? 1 : 0));
    WritePrivateProfileStringA("Window", "WindowMode", szText, WINMODE_INI);

    wsprintfA(szText, "%d", (g_bBorderless ? 1 : 0));
    WritePrivateProfileStringA("Window", "Borderless", szText, WINMODE_INI);
}

// <- ResolutionChangeState (resolution.cpp). Changes resolution and/or mode in game, modeled on the
// 97k's ChangeWindowState.
void ResolutionChangeState(bool bWindowMode, bool bBorderless, int iIndex)
{
    if (iIndex < 0 || iIndex >= g_iResListCount)
        iIndex = g_iResCurrent;

    // The current one is -1 when the startup resolution did not fit in the full list (ResolutionIndexOf):
    // without a valid index there is nothing to read in g_ResList.
    if (iIndex < 0 || iIndex >= g_iResListCount)
        return;

    bool bWasWindowed   = g_bWindowMode;
    bool bWasBorderless = g_bBorderless;

    bool bModeChanged = (bWindowMode != bWasWindowed) || (bBorderless != bWasBorderless);
    bool bResChanged  = (iIndex != g_iResCurrent);

    if (bModeChanged == false && bResChanged == false)
        return;

    g_iResCurrent = iIndex;

    int iWidth  = g_ResList[iIndex].iWidth;
    int iHeight = g_ResList[iIndex].iHeight;

    ResolutionWriteGlobals(iWidth, iHeight);

    g_bWindowMode = bWindowMode;
    g_bBorderless = bBorderless;

    // In full screen the desktop resolution follows; when going back to windowed, it restores the original mode.
    if (bWindowMode == false)
    {
        WinModeSetDisplayMode(iWidth, iHeight);
    }
    else if (bWasWindowed == false)
    {
        ChangeDisplaySettingsA(NULL, 0);
    }

    if (g_hWnd != NULL && IsWindow(g_hWnd))
    {
        WinModeApply(g_hWnd);
    }

    // The text only follows the new size after this.
    ResolutionReloadFonts();

    ResolutionSave();

    g_ErrorReport.Write("> [DEV_WINDOW_MODE] in-game change: %dx%d, mode=%s borderless=%d.\r\n",
        iWidth, iHeight, (bWindowMode ? "window" : "full screen"), (int)bBorderless);
}

// <- ResolutionSetFontHeight (resolution.cpp). Fixes the font size (0 = automatic by
// width), recreates the fonts and saves to the .ini.
void ResolutionSetFontHeight(int iHeight)
{
    if (iHeight != 0)
    {
        if (iHeight < WINMODE_FONT_MIN) iHeight = WINMODE_FONT_MIN;
        if (iHeight > WINMODE_FONT_MAX) iHeight = WINMODE_FONT_MAX;
    }

    g_iFontOverride = iHeight;

    FontHeight = (iHeight != 0) ? iHeight : WinModeCalcFontHeight(WindowWidth);

    ResolutionReloadFonts();

    char szText[32];
    wsprintfA(szText, "%d", iHeight);
    WritePrivateProfileStringA("Window", "FontHeight", szText, WINMODE_INI);
}

// <- ResolutionGetCount / ResolutionGetCurrent / ResolutionGetEntry (resolution.cpp).
int ResolutionGetCount(void)
{
    return g_iResListCount;
}

int ResolutionGetCurrent(void)
{
    return g_iResCurrent;
}

bool ResolutionGetEntry(int iIndex, RESOLUTION_ENTRY* pEntry)
{
    if (pEntry == NULL || iIndex < 0 || iIndex >= g_iResListCount)
        return false;

    *pEntry = g_ResList[iIndex];

    return true;
}

// <- ResolutionIsAspect (resolution.cpp). iWidth:iHeight == iNum:iDen, with 1% slack.
static bool ResolutionIsAspect(int iWidth, int iHeight, int iNum, int iDen)
{
    int iA = iWidth  * iDen;
    int iB = iHeight * iNum;

    int iDiff = (iA > iB) ? (iA - iB) : (iB - iA);

    return (iDiff * 100) <= iB;
}

// <- ResolutionGetAspect (resolution.cpp).
int ResolutionGetAspect(int iIndex)
{
    if (iIndex < 0 || iIndex >= g_iResListCount)
        return RES_ASPECT_OTHER;

    int iWidth  = g_ResList[iIndex].iWidth;
    int iHeight = g_ResList[iIndex].iHeight;

    if (ResolutionIsAspect(iWidth, iHeight, 4, 3))
        return RES_ASPECT_4_3;

    if (ResolutionIsAspect(iWidth, iHeight, 16, 9))
        return RES_ASPECT_16_9;

    return RES_ASPECT_OTHER;
}

// <- WinModeIsWindowed / WinModeIsBorderless (winmode.cpp).
bool WinModeIsWindowed(void)
{
    return g_bWindowMode;
}

bool WinModeIsBorderless(void)
{
    return g_bBorderless;
}

// FIX (2026-12-03, found in game): ReceiveTalk (0x004301BE), ReceiveTrade (0x00432C35) and SendCharacterWalkPath
// (0x004904B7) call SetCursorPos with a client-area coordinate. In a window the cursor landed outside the game
// (on the desktop) and the next click took the focus away from it; converted to the screen, it still jumped to
// another place every time an NPC / shop / trade window opened or closed. The cursor now stays where the
// player left it, as with the SpdMu97x DLL, which swallowed these calls (SPD_CURSOR_FIX). The game reads the
// real cursor position on the next frame, so nothing else changes.
void WinModeSetCursorPos(int x, int y)
{
    (void)x;
    (void)y;
}

#endif // DEV_WINDOW_MODE
