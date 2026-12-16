#pragma once
// Win32 compatibility layer for the MU 0.97d Android/SDL2 port.
// Only what the client uses. Types keep their 32-bit Win32 sizes (build for a 32-bit ABI:
// armeabi-v7a on Android, -m32 on Linux) so the C_ASSERT struct checks of the port hold.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <wchar.h>

#ifdef __cplusplus
#define WINEXTERN extern "C"
#else
#define WINEXTERN extern
#endif

// ---- compiler ----
#ifndef __forceinline
#define __forceinline inline __attribute__((always_inline))
#endif
#define __int64 long long
#define __stdcall
#define __cdecl
#define WINAPI
#define APIENTRY
#define CALLBACK
#define PASCAL
#define FAR
#define NEAR
#define IN
#define OUT
#define CONST const
#define VOID void
#define C_ASSERT(e) static_assert((e), #e)
#define FIELD_OFFSET(t, f) ((LONG)offsetof(t, f))
#define UNREFERENCED_PARAMETER(p) (void)(p)
#define _countof(a) (sizeof(a) / sizeof((a)[0]))

// ---- types ----
typedef int BOOL;
typedef unsigned char BYTE, UCHAR, BOOLEAN;
typedef unsigned short WORD, USHORT;
typedef short SHORT;
typedef uint32_t DWORD, ULONG, UINT32;
typedef int32_t LONG, INT32;
typedef unsigned int UINT;
typedef int INT;
typedef float FLOAT;
typedef char CHAR;
typedef wchar_t WCHAR;
typedef long long LONGLONG, INT64;
typedef unsigned long long ULONGLONG, DWORDLONG, UINT64;
typedef intptr_t INT_PTR, LONG_PTR;
typedef uintptr_t UINT_PTR, ULONG_PTR, DWORD_PTR, SIZE_T;
typedef void* HANDLE;
typedef void* PVOID;
typedef void* LPVOID;
typedef const void* LPCVOID;
typedef char* LPSTR, *PSTR;
typedef const char* LPCSTR, *PCSTR;
typedef char* LPTSTR;
typedef const char* LPCTSTR;
typedef wchar_t* LPWSTR;
typedef const wchar_t* LPCWSTR;
typedef BYTE* LPBYTE, *PBYTE;
typedef DWORD* LPDWORD, *PDWORD;
typedef WORD* LPWORD;
typedef LONG* LPLONG;
typedef BOOL* LPBOOL;
typedef UINT* PUINT;
typedef int* LPINT;
typedef UINT_PTR WPARAM;
typedef LONG_PTR LPARAM;
typedef LONG_PTR LRESULT;
typedef LONG HRESULT;
typedef DWORD COLORREF;
typedef WORD ATOM;
typedef char TCHAR;

#define DECLARE_HANDLE(n) struct n##__; typedef struct n##__* n
DECLARE_HANDLE(HWND);
DECLARE_HANDLE(HINSTANCE);
DECLARE_HANDLE(HICON);
DECLARE_HANDLE(HMENU);
DECLARE_HANDLE(HKEY);
DECLARE_HANDLE(HGLRC);
DECLARE_HANDLE(HIMC);
DECLARE_HANDLE(HMMIO);
DECLARE_HANDLE(HBRUSH);
typedef HICON HCURSOR;
typedef HINSTANCE HMODULE;
typedef void* HGDIOBJ;
struct WinDC;
struct WinFont;
struct WinBitmap;
typedef WinDC* HDC;
typedef WinFont* HFONT;
typedef WinBitmap* HBITMAP;
typedef void* FARPROC;

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#define INFINITE 0xFFFFFFFF
#define INVALID_HANDLE_VALUE ((HANDLE)(LONG_PTR)-1)
#define S_OK ((HRESULT)0)
#define S_FALSE ((HRESULT)1)
#define E_FAIL ((HRESULT)0x80004005L)
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define ERROR_SUCCESS 0L
#define ERROR_FILE_NOT_FOUND 2L
#define ERROR_ALREADY_EXISTS 183L

#define LOBYTE(w) ((BYTE)(((DWORD_PTR)(w)) & 0xff))
#define HIBYTE(w) ((BYTE)((((DWORD_PTR)(w)) >> 8) & 0xff))
#define LOWORD(l) ((WORD)(((DWORD_PTR)(l)) & 0xffff))
#define HIWORD(l) ((WORD)((((DWORD_PTR)(l)) >> 16) & 0xffff))
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define MAKELPARAM(l, h) ((LPARAM)(DWORD)MAKELONG(l, h))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#define GetRValue(c) (LOBYTE(c))
#define GetGValue(c) (LOBYTE(((WORD)(c)) >> 8))
#define GetBValue(c) (LOBYTE((c) >> 16))
#define GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))

#ifdef __cplusplus
template <class T> inline T max(T a, T b) { return a > b ? a : b; }
template <class T> inline T min(T a, T b) { return a < b ? a : b; }
template <class A, class B> inline auto max(A a, B b) -> decltype(a + b) { return a > b ? a : b; }
template <class A, class B> inline auto min(A a, B b) -> decltype(a + b) { return a < b ? a : b; }
#endif

typedef struct tagPOINT { LONG x, y; } POINT, *LPPOINT, *PPOINT;
typedef struct tagSIZE { LONG cx, cy; } SIZE, *LPSIZE, *PSIZE;
typedef struct tagRECT { LONG left, top, right, bottom; } RECT, *LPRECT, *PRECT;
typedef const RECT* LPCRECT;
typedef struct tagMSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG, *LPMSG;
typedef struct _SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME, *LPSYSTEMTIME;
typedef struct _FILETIME { DWORD dwLowDateTime, dwHighDateTime; } FILETIME;
typedef union _LARGE_INTEGER { struct { DWORD LowPart; LONG HighPart; }; LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct _GUID { DWORD Data1; WORD Data2; WORD Data3; BYTE Data4[8]; } GUID, IID, CLSID;
typedef const GUID& REFGUID;
typedef const IID& REFIID;
typedef const CLSID& REFCLSID;
typedef struct _OVERLAPPED { ULONG_PTR Internal, InternalHigh; DWORD Offset, OffsetHigh; HANDLE hEvent; } OVERLAPPED, *LPOVERLAPPED;
typedef struct _SECURITY_ATTRIBUTES { DWORD nLength; LPVOID lpSecurityDescriptor; BOOL bInheritHandle; } SECURITY_ATTRIBUTES, *LPSECURITY_ATTRIBUTES;

// ---- windows / messages ----
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef void (*TIMERPROC)(HWND, UINT, UINT_PTR, DWORD);
typedef struct tagWNDCLASSA {
    UINT style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance;
    HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName;
} WNDCLASS, WNDCLASSA;
typedef struct tagWNDCLASSEXA {
    UINT cbSize; UINT style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance;
    HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName; HICON hIconSm;
} WNDCLASSEX, WNDCLASSEXA;

#define WM_NULL 0x0000
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_SHOWWINDOW 0x0018
#define WM_ACTIVATEAPP 0x001C
#define WM_SETCURSOR 0x0020
#define WM_GETMINMAXINFO 0x0024
#define WM_WINDOWPOSCHANGING 0x0046
#define WM_WINDOWPOSCHANGED 0x0047
#define WM_NCHITTEST 0x0084
#define WM_NCLBUTTONDOWN 0x00A1
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_SYSCHAR 0x0106
#define WM_IME_STARTCOMPOSITION 0x010D
#define WM_IME_ENDCOMPOSITION 0x010E
#define WM_IME_COMPOSITION 0x010F
#define WM_COMMAND 0x0111
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_RBUTTONDBLCLK 0x0206
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MOUSEWHEEL 0x020A
#define WM_SIZING 0x0214
#define WM_CAPTURECHANGED 0x0215
#define WM_MOVING 0x0216
#define WM_ENTERSIZEMOVE 0x0231
#define WM_EXITSIZEMOVE 0x0232
#define WM_IME_SETCONTEXT 0x0281
#define WM_IME_NOTIFY 0x0282
#define WM_IME_CONTROL 0x0283
#define WM_IME_CHAR 0x0286
#define WM_DISPLAYCHANGE 0x007E
#define WM_USER 0x0400
#define WM_APP 0x8000
#define WA_INACTIVE 0
#define WA_ACTIVE 1
#define WA_CLICKACTIVE 2
#define SIZE_MINIMIZED 1
#define SIZE_MAXIMIZED 2
#define SIZE_RESTORED 0
#define SC_MINIMIZE 0xF020
#define SC_MAXIMIZE 0xF030
#define SC_RESTORE 0xF120
#define SC_CLOSE 0xF060
#define SC_KEYMENU 0xF100
#define SC_SCREENSAVE 0xF140
#define SC_MONITORPOWER 0xF170
#define MK_LBUTTON 0x0001
#define MK_RBUTTON 0x0002
#define MK_SHIFT 0x0004
#define MK_CONTROL 0x0008
#define PM_NOREMOVE 0x0000
#define PM_REMOVE 0x0001
#define CS_VREDRAW 0x0001
#define CS_HREDRAW 0x0002
#define CS_DBLCLKS 0x0008
#define CS_OWNDC 0x0020
#define WS_OVERLAPPED 0x00000000L
#define WS_POPUP 0x80000000L
#define WS_CHILD 0x40000000L
#define WS_MINIMIZE 0x20000000L
#define WS_VISIBLE 0x10000000L
#define WS_CLIPSIBLINGS 0x04000000L
#define WS_CLIPCHILDREN 0x02000000L
#define WS_MAXIMIZE 0x01000000L
#define WS_CAPTION 0x00C00000L
#define WS_BORDER 0x00800000L
#define WS_SYSMENU 0x00080000L
#define WS_THICKFRAME 0x00040000L
#define WS_MINIMIZEBOX 0x00020000L
#define WS_MAXIMIZEBOX 0x00010000L
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define WS_EX_TOPMOST 0x00000008L
#define WS_EX_APPWINDOW 0x00040000L
#define WS_EX_TOOLWINDOW 0x00000080L
#define ES_MULTILINE 0x0004L
#define ES_AUTOHSCROLL 0x0080L
#define ES_PASSWORD 0x0020L
#define GWL_STYLE (-16)
#define GWL_EXSTYLE (-20)
#define GWL_WNDPROC (-4)
#define GWLP_WNDPROC (-4)
#define GWLP_USERDATA (-21)
#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_NORMAL 1
#define SW_SHOWMINIMIZED 2
#define SW_MAXIMIZE 3
#define SW_SHOW 5
#define SW_MINIMIZE 6
#define SW_RESTORE 9
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOZORDER 0x0004
#define SWP_NOACTIVATE 0x0010
#define SWP_FRAMECHANGED 0x0020
#define SWP_SHOWWINDOW 0x0040
#define HWND_TOP ((HWND)0)
#define HWND_TOPMOST ((HWND)-1)
#define HWND_NOTOPMOST ((HWND)-2)
#define CW_USEDEFAULT ((int)0x80000000)
#define IDC_ARROW ((LPCSTR)32512)
#define IDI_APPLICATION ((LPCSTR)32512)
#define MAKEINTRESOURCE(i) ((LPSTR)((ULONG_PTR)((WORD)(i))))
#define COLOR_WINDOW 5
#define BLACK_BRUSH 4
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_CXFRAME 32
#define SM_CYFRAME 33
#define SM_CYCAPTION 4
#define SPI_SETSCREENSAVERRUNNING 97
#define SPI_SETSCREENSAVETIMEOUT 15
#define SPI_GETSCREENSAVETIMEOUT 14
#define SPIF_SENDCHANGE 2
#define MB_OK 0x0
#define MB_OKCANCEL 0x1
#define MB_YESNO 0x4
#define MB_ICONSTOP 0x10
#define MB_ICONERROR 0x10
#define MB_ICONQUESTION 0x20
#define MB_ICONEXCLAMATION 0x30
#define MB_ICONWARNING 0x30
#define MB_ICONINFORMATION 0x40
#define MB_SYSTEMMODAL 0x1000
#define MB_TOPMOST 0x40000
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7

#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_MBUTTON 0x04
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_HANGUL 0x15
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SNAPSHOT 0x2C
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_NUMPAD0 0x60
#define VK_MULTIPLY 0x6A
#define VK_ADD 0x6B
#define VK_SUBTRACT 0x6D
#define VK_DIVIDE 0x6F
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_LSHIFT 0xA0
#define VK_RSHIFT 0xA1
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3

// ---- display ----
#define CCHDEVICENAME 32
#define CCHFORMNAME 32
typedef struct _devicemodeA {
    BYTE dmDeviceName[CCHDEVICENAME]; WORD dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra; DWORD dmFields;
    struct { short dmOrientation, dmPaperSize, dmPaperLength, dmPaperWidth, dmScale, dmCopies, dmDefaultSource, dmPrintQuality; };
    short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate; BYTE dmFormName[CCHFORMNAME];
    WORD dmLogPixels; DWORD dmBitsPerPel, dmPelsWidth, dmPelsHeight; DWORD dmDisplayFlags; DWORD dmDisplayFrequency;
    DWORD dmICMMethod, dmICMIntent, dmMediaType, dmDitherType, dmReserved1, dmReserved2, dmPanningWidth, dmPanningHeight;
} DEVMODEA, DEVMODE, *LPDEVMODE, *LPDEVMODEA;
#define DM_BITSPERPEL 0x00040000L
#define DM_PELSWIDTH 0x00080000L
#define DM_PELSHEIGHT 0x00100000L
#define DM_DISPLAYFREQUENCY 0x00400000L
#define CDS_FULLSCREEN 0x00000004
#define CDS_TEST 0x00000002
#define DISP_CHANGE_SUCCESSFUL 0
#define DISP_CHANGE_FAILED -1
#define ENUM_CURRENT_SETTINGS ((DWORD)-1)
#define ENUM_REGISTRY_SETTINGS ((DWORD)-2)

typedef struct tagPIXELFORMATDESCRIPTOR {
    WORD nSize, nVersion; DWORD dwFlags; BYTE iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift,
    cBlueBits, cBlueShift, cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits, cAccumGreenBits, cAccumBlueBits,
    cAccumAlphaBits, cDepthBits, cStencilBits, cAuxBuffers, iLayerType, bReserved; DWORD dwLayerMask, dwVisibleMask, dwDamageMask;
} PIXELFORMATDESCRIPTOR, *LPPIXELFORMATDESCRIPTOR, *PPIXELFORMATDESCRIPTOR;
#define PFD_DOUBLEBUFFER 0x00000001
#define PFD_DRAW_TO_WINDOW 0x00000004
#define PFD_SUPPORT_OPENGL 0x00000020
#define PFD_GENERIC_FORMAT 0x00000040
#define PFD_TYPE_RGBA 0
#define PFD_MAIN_PLANE 0

// ---- GDI ----
typedef struct tagBITMAPINFOHEADER {
    DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER, *LPBITMAPINFOHEADER;
typedef struct tagRGBQUAD { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
typedef struct tagBITMAPINFO { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; } BITMAPINFO, *LPBITMAPINFO;
#pragma pack(push, 2)
typedef struct tagBITMAPFILEHEADER { WORD bfType; DWORD bfSize; WORD bfReserved1, bfReserved2; DWORD bfOffBits; } BITMAPFILEHEADER;
#pragma pack(pop)
#define BI_RGB 0
#define DIB_RGB_COLORS 0
#define TRANSPARENT 1
#define OPAQUE 2
#define FW_NORMAL 400
#define FW_BOLD 700
#define ANSI_CHARSET 0
#define DEFAULT_CHARSET 1
#define HANGEUL_CHARSET 129
#define SHIFTJIS_CHARSET 128
#define GB2312_CHARSET 134
#define CHINESEBIG5_CHARSET 136
#define OUT_DEFAULT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define DEFAULT_QUALITY 0
#define NONANTIALIASED_QUALITY 3
#define ANTIALIASED_QUALITY 4
#define DEFAULT_PITCH 0
#define FF_DONTCARE 0
#define SRCCOPY 0x00CC0020

WINEXTERN HFONT CreateFontA(int h, int w, int esc, int orient, int weight, DWORD italic, DWORD underline, DWORD strike,
                            DWORD charset, DWORD outPrec, DWORD clipPrec, DWORD quality, DWORD pitch, LPCSTR face);
#define CreateFont CreateFontA
WINEXTERN HDC CreateCompatibleDC(HDC hdc);
WINEXTERN HBITMAP CreateDIBSection(HDC hdc, const BITMAPINFO* bmi, UINT usage, void** bits, HANDLE section, DWORD offset);
WINEXTERN HGDIOBJ SelectObject(HDC hdc, HGDIOBJ obj);
WINEXTERN BOOL DeleteObject(HGDIOBJ obj);
WINEXTERN BOOL DeleteDC(HDC hdc);
WINEXTERN HDC GetDC(HWND hWnd);
WINEXTERN int ReleaseDC(HWND hWnd, HDC hdc);
WINEXTERN COLORREF SetTextColor(HDC hdc, COLORREF c);
WINEXTERN COLORREF SetBkColor(HDC hdc, COLORREF c);
WINEXTERN int SetBkMode(HDC hdc, int mode);
WINEXTERN BOOL TextOutA(HDC hdc, int x, int y, LPCSTR s, int len);
#define TextOut TextOutA
WINEXTERN BOOL GetTextExtentPoint32A(HDC hdc, LPCSTR s, int len, LPSIZE sz);
#define GetTextExtentPointA GetTextExtentPoint32A
#define GetTextExtentPoint GetTextExtentPoint32A
#define GetTextExtentPoint32 GetTextExtentPoint32A
WINEXTERN HGDIOBJ GetStockObject(int i);
WINEXTERN BOOL SetRect(LPRECT r, int l, int t, int ri, int b);
WINEXTERN int ChoosePixelFormat(HDC hdc, const PIXELFORMATDESCRIPTOR* pfd);
WINEXTERN BOOL SetPixelFormat(HDC hdc, int fmt, const PIXELFORMATDESCRIPTOR* pfd);
WINEXTERN int DescribePixelFormat(HDC hdc, int fmt, UINT bytes, LPPIXELFORMATDESCRIPTOR pfd);
WINEXTERN BOOL SwapBuffers(HDC hdc);
WINEXTERN HGLRC wglCreateContext(HDC hdc);
WINEXTERN BOOL wglMakeCurrent(HDC hdc, HGLRC rc);
WINEXTERN BOOL wglDeleteContext(HGLRC rc);
WINEXTERN void* wglGetProcAddress(LPCSTR name);

// ---- window API ----
WINEXTERN ATOM RegisterClassA(const WNDCLASSA* wc);
WINEXTERN ATOM RegisterClassExA(const WNDCLASSEXA* wc);
#define RegisterClass RegisterClassA
#define RegisterClassEx RegisterClassExA
WINEXTERN BOOL UnregisterClassA(LPCSTR name, HINSTANCE h);
#define UnregisterClass UnregisterClassA
WINEXTERN HWND CreateWindowExA(DWORD exStyle, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w, int h,
                               HWND parent, HMENU menu, HINSTANCE inst, LPVOID param);
#define CreateWindowEx CreateWindowExA
#define CreateWindowA(c, t, s, x, y, w, h, p, m, i, pa) CreateWindowExA(0, c, t, s, x, y, w, h, p, m, i, pa)
#define CreateWindow CreateWindowA
WINEXTERN BOOL DestroyWindow(HWND h);
WINEXTERN BOOL ShowWindow(HWND h, int cmd);
WINEXTERN BOOL UpdateWindow(HWND h);
WINEXTERN BOOL IsWindow(HWND h);
WINEXTERN BOOL IsIconic(HWND h);
WINEXTERN BOOL IsWindowVisible(HWND h);
WINEXTERN HWND SetFocus(HWND h);
WINEXTERN HWND GetFocus(void);
WINEXTERN HWND GetActiveWindow(void);
WINEXTERN HWND GetForegroundWindow(void);
WINEXTERN BOOL SetForegroundWindow(HWND h);
WINEXTERN HWND SetActiveWindow(HWND h);
WINEXTERN HWND FindWindowA(LPCSTR cls, LPCSTR title);
#define FindWindow FindWindowA
WINEXTERN BOOL SetWindowTextA(HWND h, LPCSTR s);
#define SetWindowText SetWindowTextA
WINEXTERN int GetWindowTextA(HWND h, LPSTR s, int n);
#define GetWindowText GetWindowTextA
WINEXTERN BOOL GetClientRect(HWND h, LPRECT r);
WINEXTERN BOOL GetWindowRect(HWND h, LPRECT r);
WINEXTERN BOOL AdjustWindowRect(LPRECT r, DWORD style, BOOL menu);
WINEXTERN BOOL AdjustWindowRectEx(LPRECT r, DWORD style, BOOL menu, DWORD ex);
WINEXTERN BOOL MoveWindow(HWND h, int x, int y, int w, int hgt, BOOL repaint);
WINEXTERN BOOL SetWindowPos(HWND h, HWND after, int x, int y, int cx, int cy, UINT flags);
WINEXTERN LONG GetWindowLongA(HWND h, int i);
WINEXTERN LONG SetWindowLongA(HWND h, int i, LONG v);
#define GetWindowLong GetWindowLongA
#define SetWindowLong SetWindowLongA
#define GetWindowLongPtr GetWindowLongA
#define SetWindowLongPtr SetWindowLongA
WINEXTERN LRESULT DefWindowProcA(HWND h, UINT m, WPARAM w, LPARAM l);
#define DefWindowProc DefWindowProcA
WINEXTERN LRESULT CallWindowProcA(WNDPROC p, HWND h, UINT m, WPARAM w, LPARAM l);
#define CallWindowProc CallWindowProcA
WINEXTERN LRESULT SendMessageA(HWND h, UINT m, WPARAM w, LPARAM l);
#define SendMessage SendMessageA
WINEXTERN BOOL PostMessageA(HWND h, UINT m, WPARAM w, LPARAM l);
#define PostMessage PostMessageA
WINEXTERN void PostQuitMessage(int code);
WINEXTERN BOOL PeekMessageA(LPMSG msg, HWND h, UINT a, UINT b, UINT remove);
#define PeekMessage PeekMessageA
WINEXTERN BOOL GetMessageA(LPMSG msg, HWND h, UINT a, UINT b);
#define GetMessage GetMessageA
WINEXTERN BOOL TranslateMessage(const MSG* msg);
WINEXTERN LRESULT DispatchMessageA(const MSG* msg);
#define DispatchMessage DispatchMessageA
WINEXTERN BOOL WaitMessage(void);
WINEXTERN UINT_PTR SetTimer(HWND h, UINT_PTR id, UINT elapse, TIMERPROC fn);
WINEXTERN BOOL KillTimer(HWND h, UINT_PTR id);
WINEXTERN int MessageBoxA(HWND h, LPCSTR text, LPCSTR caption, UINT type);
#define MessageBox MessageBoxA
WINEXTERN SHORT GetAsyncKeyState(int vk);
WINEXTERN SHORT GetKeyState(int vk);
WINEXTERN BOOL GetCursorPos(LPPOINT p);
WINEXTERN BOOL SetCursorPos(int x, int y);
WINEXTERN BOOL ScreenToClient(HWND h, LPPOINT p);
WINEXTERN BOOL ClientToScreen(HWND h, LPPOINT p);
WINEXTERN int ShowCursor(BOOL show);
WINEXTERN HCURSOR SetCursor(HCURSOR c);
WINEXTERN HCURSOR LoadCursorA(HINSTANCE h, LPCSTR name);
#define LoadCursor LoadCursorA
WINEXTERN HICON LoadIconA(HINSTANCE h, LPCSTR name);
#define LoadIcon LoadIconA
WINEXTERN HWND SetCapture(HWND h);
WINEXTERN BOOL ReleaseCapture(void);
WINEXTERN BOOL ClipCursor(const RECT* r);
WINEXTERN int GetSystemMetrics(int i);
WINEXTERN BOOL SystemParametersInfoA(UINT a, UINT b, PVOID c, UINT d);
#define SystemParametersInfo SystemParametersInfoA
WINEXTERN LONG ChangeDisplaySettingsA(LPDEVMODEA dm, DWORD flags);
#define ChangeDisplaySettings ChangeDisplaySettingsA
WINEXTERN BOOL EnumDisplaySettingsA(LPCSTR dev, DWORD mode, LPDEVMODEA dm);
#define EnumDisplaySettings EnumDisplaySettingsA
WINEXTERN BOOL InvalidateRect(HWND h, const RECT* r, BOOL erase);
WINEXTERN BOOL ValidateRect(HWND h, const RECT* r);
WINEXTERN BOOL FlashWindow(HWND h, BOOL invert);
WINEXTERN HINSTANCE GetModuleHandleA(LPCSTR name);
#define GetModuleHandle GetModuleHandleA

// ---- IME (no IME on Android; text comes as WM_CHAR) ----
typedef struct tagCOMPOSITIONFORM { DWORD dwStyle; POINT ptCurrentPos; RECT rcArea; } COMPOSITIONFORM, *LPCOMPOSITIONFORM;
#define CFS_POINT 0x0002
#define IMC_SETCOMPOSITIONWINDOW 0x000C
#define IME_CMODE_ALPHANUMERIC 0x0000
#define IME_CMODE_NATIVE 0x0001
#define IME_SMODE_NONE 0x0000
#define GCS_COMPSTR 0x0008
#define GCS_RESULTSTR 0x0800
WINEXTERN HIMC ImmGetContext(HWND h);
WINEXTERN BOOL ImmReleaseContext(HWND h, HIMC c);
WINEXTERN BOOL ImmGetConversionStatus(HIMC c, LPDWORD conv, LPDWORD sent);
WINEXTERN BOOL ImmSetConversionStatus(HIMC c, DWORD conv, DWORD sent);
WINEXTERN BOOL ImmSetCompositionWindow(HIMC c, LPCOMPOSITIONFORM f);
WINEXTERN LONG ImmGetCompositionStringA(HIMC c, DWORD i, LPVOID buf, DWORD len);
#define ImmGetCompositionString ImmGetCompositionStringA
WINEXTERN HWND ImmGetDefaultIMEWnd(HWND h);
WINEXTERN BOOL ImmSetOpenStatus(HIMC c, BOOL open);
WINEXTERN BOOL ImmGetOpenStatus(HIMC c);

// ---- files ----
#define GENERIC_READ 0x80000000L
#define GENERIC_WRITE 0x40000000L
#define FILE_SHARE_READ 0x00000001
#define FILE_SHARE_WRITE 0x00000002
#define CREATE_NEW 1
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define TRUNCATE_EXISTING 5
#define FILE_ATTRIBUTE_READONLY 0x01
#define FILE_ATTRIBUTE_HIDDEN 0x02
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define INVALID_FILE_SIZE ((DWORD)0xFFFFFFFF)
#define INVALID_SET_FILE_POINTER ((DWORD)-1)
typedef struct _WIN32_FIND_DATAA {
    DWORD dwFileAttributes; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime; DWORD nFileSizeHigh, nFileSizeLow;
    DWORD dwReserved0, dwReserved1; CHAR cFileName[MAX_PATH]; CHAR cAlternateFileName[14];
} WIN32_FIND_DATA, WIN32_FIND_DATAA, *LPWIN32_FIND_DATAA;
WINEXTERN HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl);
#define CreateFile CreateFileA
WINEXTERN BOOL ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD read, LPOVERLAPPED ov);
WINEXTERN BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD written, LPOVERLAPPED ov);
WINEXTERN BOOL CloseHandle(HANDLE h);
WINEXTERN DWORD GetFileSize(HANDLE h, LPDWORD high);
WINEXTERN DWORD SetFilePointer(HANDLE h, LONG dist, LONG* high, DWORD method);
WINEXTERN BOOL FlushFileBuffers(HANDLE h);
WINEXTERN BOOL DeleteFileA(LPCSTR name);
#define DeleteFile DeleteFileA
WINEXTERN BOOL CopyFileA(LPCSTR a, LPCSTR b, BOOL failIfExists);
#define CopyFile CopyFileA
WINEXTERN BOOL CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES sa);
#define CreateDirectory CreateDirectoryA
WINEXTERN DWORD GetFileAttributesA(LPCSTR name);
#define GetFileAttributes GetFileAttributesA
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
WINEXTERN HANDLE FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA fd);
#define FindFirstFile FindFirstFileA
WINEXTERN BOOL FindNextFileA(HANDLE h, LPWIN32_FIND_DATAA fd);
#define FindNextFile FindNextFileA
WINEXTERN BOOL FindClose(HANDLE h);
WINEXTERN DWORD GetCurrentDirectoryA(DWORD n, LPSTR buf);
#define GetCurrentDirectory GetCurrentDirectoryA
WINEXTERN BOOL SetCurrentDirectoryA(LPCSTR p);
#define SetCurrentDirectory SetCurrentDirectoryA
WINEXTERN DWORD GetModuleFileNameA(HMODULE h, LPSTR buf, DWORD n);
#define GetModuleFileName GetModuleFileNameA
WINEXTERN DWORD GetFullPathNameA(LPCSTR name, DWORD n, LPSTR buf, LPSTR* filePart);
#define GetFullPathName GetFullPathNameA
WINEXTERN UINT GetSystemDirectoryA(LPSTR buf, UINT n);
#define GetSystemDirectory GetSystemDirectoryA
WINEXTERN UINT GetWindowsDirectoryA(LPSTR buf, UINT n);
#define GetWindowsDirectory GetWindowsDirectoryA
WINEXTERN LPSTR GetCommandLineA(void);
#define GetCommandLine GetCommandLineA
WINEXTERN UINT WinExec(LPCSTR cmd, UINT show);
WINEXTERN HINSTANCE ShellExecuteA(HWND h, LPCSTR op, LPCSTR file, LPCSTR params, LPCSTR dir, int show);
#define ShellExecute ShellExecuteA
// Win32 paths ("Data\\Player\\x.bmd") -> host path (slashes, case-insensitive lookup under the data root).
WINEXTERN const char* WinPathToHost(const char* winPath, char* out, size_t outSize);
WINEXTERN FILE* WinFopen(const char* name, const char* mode);

// ---- ini / registry ----
WINEXTERN UINT GetPrivateProfileIntA(LPCSTR app, LPCSTR key, int def, LPCSTR file);
#define GetPrivateProfileInt GetPrivateProfileIntA
WINEXTERN DWORD GetPrivateProfileStringA(LPCSTR app, LPCSTR key, LPCSTR def, LPSTR out, DWORD n, LPCSTR file);
#define GetPrivateProfileString GetPrivateProfileStringA
WINEXTERN BOOL WritePrivateProfileStringA(LPCSTR app, LPCSTR key, LPCSTR val, LPCSTR file);
#define WritePrivateProfileString WritePrivateProfileStringA
#define HKEY_CLASSES_ROOT ((HKEY)(ULONG_PTR)0x80000000)
#define HKEY_CURRENT_USER ((HKEY)(ULONG_PTR)0x80000001)
#define HKEY_LOCAL_MACHINE ((HKEY)(ULONG_PTR)0x80000002)
#define KEY_QUERY_VALUE 0x0001
#define KEY_SET_VALUE 0x0002
#define KEY_READ 0x20019
#define KEY_WRITE 0x20006
#define KEY_ALL_ACCESS 0xF003F
#define REG_OPTION_NON_VOLATILE 0
#define REG_SZ 1
#define REG_BINARY 3
#define REG_DWORD 4
typedef DWORD REGSAM;
WINEXTERN LONG RegOpenKeyExA(HKEY k, LPCSTR sub, DWORD opt, REGSAM sam, HKEY* out);
#define RegOpenKeyEx RegOpenKeyExA
WINEXTERN LONG RegCreateKeyExA(HKEY k, LPCSTR sub, DWORD res, LPSTR cls, DWORD opt, REGSAM sam, LPSECURITY_ATTRIBUTES sa, HKEY* out, LPDWORD disp);
#define RegCreateKeyEx RegCreateKeyExA
WINEXTERN LONG RegQueryValueExA(HKEY k, LPCSTR name, LPDWORD res, LPDWORD type, LPBYTE data, LPDWORD size);
#define RegQueryValueEx RegQueryValueExA
WINEXTERN LONG RegSetValueExA(HKEY k, LPCSTR name, DWORD res, DWORD type, const BYTE* data, DWORD size);
#define RegSetValueEx RegSetValueExA
WINEXTERN LONG RegCloseKey(HKEY k);

// ---- system / time ----
typedef struct _MEMORYSTATUS { DWORD dwLength, dwMemoryLoad; SIZE_T dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual; } MEMORYSTATUS, *LPMEMORYSTATUS;
typedef struct _OSVERSIONINFOA { DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId; CHAR szCSDVersion[128]; } OSVERSIONINFO, OSVERSIONINFOA, *LPOSVERSIONINFOA;
#define VER_PLATFORM_WIN32s 0
#define VER_PLATFORM_WIN32_WINDOWS 1
#define VER_PLATFORM_WIN32_NT 2
typedef struct tagVS_FIXEDFILEINFO { DWORD dwSignature, dwStrucVersion, dwFileVersionMS, dwFileVersionLS, dwProductVersionMS, dwProductVersionLS, dwFileFlagsMask, dwFileFlags, dwFileOS, dwFileType, dwFileSubtype, dwFileDateMS, dwFileDateLS; } VS_FIXEDFILEINFO;
WINEXTERN DWORD GetTickCount(void);
WINEXTERN DWORD timeGetTime(void);
WINEXTERN UINT timeBeginPeriod(UINT p);
WINEXTERN UINT timeEndPeriod(UINT p);
WINEXTERN void Sleep(DWORD ms);
WINEXTERN BOOL QueryPerformanceCounter(LARGE_INTEGER* c);
WINEXTERN BOOL QueryPerformanceFrequency(LARGE_INTEGER* f);
WINEXTERN void GetLocalTime(LPSYSTEMTIME st);
WINEXTERN void GetSystemTime(LPSYSTEMTIME st);
WINEXTERN void GlobalMemoryStatus(LPMEMORYSTATUS ms);
WINEXTERN BOOL GetVersionExA(LPOSVERSIONINFOA v);
#define GetVersionEx GetVersionExA
WINEXTERN DWORD GetFileVersionInfoSizeA(LPCSTR f, LPDWORD h);
#define GetFileVersionInfoSize GetFileVersionInfoSizeA
WINEXTERN BOOL GetFileVersionInfoA(LPCSTR f, DWORD h, DWORD len, LPVOID data);
#define GetFileVersionInfo GetFileVersionInfoA
WINEXTERN BOOL VerQueryValueA(LPCVOID block, LPCSTR sub, LPVOID* buf, PUINT len);
#define VerQueryValue VerQueryValueA
WINEXTERN DWORD GetLastError(void);
WINEXTERN void SetLastError(DWORD e);
WINEXTERN void OutputDebugStringA(LPCSTR s);
#define OutputDebugString OutputDebugStringA
WINEXTERN HANDLE GetCurrentThread(void);
WINEXTERN HANDLE GetCurrentProcess(void);
WINEXTERN DWORD GetCurrentProcessId(void);
WINEXTERN DWORD GetCurrentThreadId(void);
WINEXTERN BOOL IsBadReadPtr(const void* p, UINT_PTR n);
WINEXTERN HMODULE LoadLibraryA(LPCSTR name);
#define LoadLibrary LoadLibraryA
WINEXTERN BOOL FreeLibrary(HMODULE h);
WINEXTERN FARPROC GetProcAddress(HMODULE h, LPCSTR name);
WINEXTERN void ExitProcess(UINT code);
WINEXTERN HANDLE CreateMutexA(LPSECURITY_ATTRIBUTES sa, BOOL owner, LPCSTR name);
#define CreateMutex CreateMutexA
WINEXTERN HANDLE CreateEventA(LPSECURITY_ATTRIBUTES sa, BOOL manual, BOOL initial, LPCSTR name);
#define CreateEvent CreateEventA
#define ZeroMemory(p, n) memset((p), 0, (n))
#define FillMemory(p, n, v) memset((p), (v), (n))
#define CopyMemory(d, s, n) memcpy((d), (s), (n))
#define MoveMemory(d, s, n) memmove((d), (s), (n))
#define SecureZeroMemory ZeroMemory

// ---- COM ----
#define CLSCTX_INPROC_SERVER 0x1
#define CLSCTX_ALL 0x17
WINEXTERN HRESULT CoInitialize(LPVOID p);
WINEXTERN void CoUninitialize(void);
WINEXTERN HRESULT CoCreateInstance(REFCLSID cls, void* outer, DWORD ctx, REFIID iid, LPVOID* out);

// ---- strings ----
#define lstrlenA(s) ((int)strlen(s))
#define lstrlen lstrlenA
#define lstrcpyA strcpy
#define lstrcpy strcpy
#define lstrcatA strcat
#define lstrcat strcat
#define lstrcmpA strcmp
#define lstrcmp strcmp
#define lstrcmpiA strcasecmp
#define lstrcmpi strcasecmp
WINEXTERN LPSTR lstrcpynA(LPSTR d, LPCSTR s, int n);
#define lstrcpyn lstrcpynA
#define wsprintfA sprintf
#define wsprintf sprintf
#define wvsprintfA vsprintf
#define wvsprintf vsprintf
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define _stricmp strcasecmp
#define stricmp strcasecmp
#define _strnicmp strncasecmp
#define strnicmp strncasecmp
#define _strdup strdup
#define _access access
WINEXTERN char* _itoa(int v, char* buf, int radix);
#define itoa _itoa
WINEXTERN char* _strupr(char* s);
WINEXTERN char* _strlwr(char* s);
#define strupr _strupr
#define strlwr _strlwr
#define CharUpperA _strupr
#define CharLowerA _strlwr
// Multibyte (DBCS) helpers: the client text is single-byte on Android (Latin locale).
#define _mbclen(p) 1u
#define _ismbblead(c) 0
#define IsDBCSLeadByte(c) FALSE
#define IsDBCSLeadByteEx(cp, c) FALSE
#define CP_ACP 0
WINEXTERN int MultiByteToWideChar(UINT cp, DWORD fl, LPCSTR s, int n, LPWSTR w, int wn);
WINEXTERN int WideCharToMultiByte(UINT cp, DWORD fl, LPCWSTR w, int wn, LPSTR s, int n, LPCSTR d, LPBOOL u);

// ---- SEH (not available: the crash handler is stubbed) ----
#define EXCEPTION_EXECUTE_HANDLER 1
#define EXCEPTION_CONTINUE_SEARCH 0
#define EXCEPTION_ACCESS_VIOLATION 0xC0000005L
#define EXCEPTION_DATATYPE_MISALIGNMENT 0x80000002L
#define EXCEPTION_BREAKPOINT 0x80000003L
#define EXCEPTION_SINGLE_STEP 0x80000004L
#define EXCEPTION_ARRAY_BOUNDS_EXCEEDED 0xC000008CL
#define EXCEPTION_FLT_DENORMAL_OPERAND 0xC000008DL
#define EXCEPTION_FLT_DIVIDE_BY_ZERO 0xC000008EL
#define EXCEPTION_FLT_INEXACT_RESULT 0xC000008FL
#define EXCEPTION_FLT_INVALID_OPERATION 0xC0000090L
#define EXCEPTION_FLT_OVERFLOW 0xC0000091L
#define EXCEPTION_FLT_STACK_CHECK 0xC0000092L
#define EXCEPTION_FLT_UNDERFLOW 0xC0000093L
#define EXCEPTION_INT_DIVIDE_BY_ZERO 0xC0000094L
#define EXCEPTION_INT_OVERFLOW 0xC0000095L
#define EXCEPTION_PRIV_INSTRUCTION 0xC0000096L
#define EXCEPTION_IN_PAGE_ERROR 0xC0000006L
#define EXCEPTION_ILLEGAL_INSTRUCTION 0xC000001DL
#define EXCEPTION_NONCONTINUABLE_EXCEPTION 0xC0000025L
#define EXCEPTION_STACK_OVERFLOW 0xC00000FDL
#define EXCEPTION_INVALID_DISPOSITION 0xC0000026L

// ---- multimedia ----
#include "win32_mm.h"
#include "win32_sock.h"

// ---- leftovers used by WinMode / Winmain ----
typedef struct tagWINDOWPOS { HWND hwnd, hwndInsertAfter; int x, y, cx, cy; UINT flags; } WINDOWPOS, *LPWINDOWPOS;
typedef struct tagPALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;
#define MAKEINTRESOURCEA MAKEINTRESOURCE
#define WS_EX_WINDOWEDGE 0x00000100L
#define WM_SETICON 0x0080
#define ICON_SMALL 0
#define ICON_BIG 1
#define SM_CXICON 11
#define SM_CYICON 12
#define SM_CXSMICON 49
#define SM_CYSMICON 50
#define IMAGE_ICON 1
#define LR_DEFAULTCOLOR 0
#define SPI_SCREENSAVERRUNNING SPI_SETSCREENSAVERRUNNING
#define MOD_ALT 0x0001
#define MOD_CONTROL 0x0002
#define QS_ALLINPUT 0x04FF
#define IMN_SETCONVERSIONMODE 0x0006
#define IMN_SETSENTENCEMODE 0x0007
WINEXTERN BOOL IsZoomed(HWND h);
WINEXTERN UINT RegisterWindowMessageA(LPCSTR s);
#define RegisterWindowMessage RegisterWindowMessageA
WINEXTERN BOOL RegisterHotKey(HWND h, int id, UINT mod, UINT vk);
WINEXTERN BOOL UnregisterHotKey(HWND h, int id);
WINEXTERN HANDLE LoadImageA(HINSTANCE h, LPCSTR name, UINT type, int cx, int cy, UINT flags);
#define LoadImage LoadImageA
WINEXTERN DWORD MsgWaitForMultipleObjects(DWORD n, const HANDLE* h, BOOL all, DWORD ms, DWORD mask);

// Every fopen of the client gets the Win32 path mapping (backslashes, case-insensitive names, data folder).
#define fopen WinFopen
// closesocket also drops the socket from the WSAAsyncSelect table.
#undef closesocket
WINEXTERN void MuSocketClosed(int s);
#ifdef __EMSCRIPTEN__
static inline int MuCloseSocket(SOCKET s) { MuSocketClosed(s); return MuWebClose(s); }
#else
static inline int MuCloseSocket(SOCKET s) { MuSocketClosed(s); return close(s); }
#endif
#define closesocket MuCloseSocket
