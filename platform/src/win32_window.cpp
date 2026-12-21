// Win32 window, message loop, input, timers, WGL and WSAAsyncSelect on SDL2.
// The game keeps its WndProc / PeekMessage loop; this file feeds it with messages made from SDL events.
#include <windows.h>
#include <SDL.h>
#include <deque>
#include <vector>
#include <string>
#include <poll.h>
#include <fcntl.h>
#include "mu_platform.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

struct WinWindow
{
    SDL_Window* sdl = nullptr;
    WNDPROC proc = nullptr;
    int logicalW = 640, logicalH = 480;
    DWORD style = 0, exStyle = 0;
    LONG userData = 0;
    bool visible = true;
    std::string title;
};

struct WinTimer { HWND hWnd; UINT_PTR id; UINT interval; DWORD next; };
struct WinAsyncSock { SOCKET s; HWND hWnd; UINT msg; LONG events; bool connected; bool writeSent; };

static WNDPROC g_classProc = nullptr;
static WinWindow* g_mainWindow = nullptr;
static SDL_GLContext g_glContext = nullptr;
static std::deque<MSG> g_queue;
static std::vector<WinTimer> g_timers;
static std::vector<WinAsyncSock> g_socks;
static bool g_quitPosted = false;
static int g_quitCode = 0;
static BYTE g_keyDown[256];
static int g_mouseX = 0, g_mouseY = 0;
static int g_fingers = 0;
static bool g_rightFromTouch = false;
static DWORD g_fingerDownTime = 0;
static int g_cursorShow = 0;

// ---------------------------------------------------------------- helpers
static void PostMsg(HWND h, UINT m, WPARAM w, LPARAM l)
{
    MSG msg;
    msg.hwnd = h; msg.message = m; msg.wParam = w; msg.lParam = l; msg.time = SDL_GetTicks();
    msg.pt.x = g_mouseX; msg.pt.y = g_mouseY;
    g_queue.push_back(msg);
}

void MuPlatformGetDrawableSize(int* w, int* h)
{
    *w = 640; *h = 480;
    if (g_mainWindow && g_mainWindow->sdl)
        SDL_GL_GetDrawableSize(g_mainWindow->sdl, w, h);
#ifdef __EMSCRIPTEN__
    // The page may set the drawing buffer itself (picture turned on its side for an upright phone):
    // the real size of the canvas wins over SDL's idea of the window.
    int cw = 0, ch = 0;
    if (emscripten_get_canvas_element_size("#canvas", &cw, &ch) == EMSCRIPTEN_RESULT_SUCCESS && cw > 0 && ch > 0)
    { *w = cw; *h = ch; }
#endif
}

void MuPlatformGetLogicalSize(int* w, int* h)
{
    *w = g_mainWindow ? g_mainWindow->logicalW : 640;
    *h = g_mainWindow ? g_mainWindow->logicalH : 480;
}

// The game works in its own resolution (640x480 .. 1280x1024). The real surface of a phone is bigger
// and wider, so the image is scaled to fit it, keeping the aspect ratio (black bars at the sides).
void MuPlatformGetViewportRect(int* x, int* y, int* w, int* h)
{
    int dw, dh, lw, lh;
    MuPlatformGetDrawableSize(&dw, &dh);
    MuPlatformGetLogicalSize(&lw, &lh);
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    // Phones and the browser: the game fills the whole screen (stretched). In the browser the page
    // can keep 4:3 by sizing the canvas itself (the ⇔ button).
    *x = 0; *y = 0; *w = dw; *h = dh;
    return;
#endif
    double s = SDL_min((double)dw / lw, (double)dh / lh);
    *w = (int)(lw * s);
    *h = (int)(lh * s);
    *x = (dw - *w) / 2;
    *y = (dh - *h) / 2;
}

// Window pixel (SDL logical units of the window) -> game coordinates.
static void WindowToGame(int wx, int wy, int* gx, int* gy)
{
    int ww, wh, dw, dh;
    SDL_GetWindowSize(g_mainWindow->sdl, &ww, &wh);
    MuPlatformGetDrawableSize(&dw, &dh);
    double px = wx * (double)dw / SDL_max(ww, 1);
    double py = wy * (double)dh / SDL_max(wh, 1);
    int vx, vy, vw, vh;
    MuPlatformGetViewportRect(&vx, &vy, &vw, &vh);
    int lw, lh;
    MuPlatformGetLogicalSize(&lw, &lh);
    int x = (int)((px - vx) * lw / SDL_max(vw, 1));
    int y = (int)((py - vy) * lh / SDL_max(vh, 1));
    *gx = SDL_clamp(x, 0, lw - 1);
    *gy = SDL_clamp(y, 0, lh - 1);
}

static WPARAM MouseKeys(void)
{
    WPARAM k = 0;
    if (g_keyDown[VK_LBUTTON]) k |= MK_LBUTTON;
    if (g_keyDown[VK_RBUTTON]) k |= MK_RBUTTON;
    if (g_keyDown[VK_SHIFT]) k |= MK_SHIFT;
    if (g_keyDown[VK_CONTROL]) k |= MK_CONTROL;
    return k;
}

static int SdlToVk(SDL_Keycode k)
{
    if (k >= SDLK_a && k <= SDLK_z) return 'A' + (k - SDLK_a);
    if (k >= SDLK_0 && k <= SDLK_9) return '0' + (k - SDLK_0);
    if (k >= SDLK_F1 && k <= SDLK_F12) return VK_F1 + (k - SDLK_F1);
    if (k >= SDLK_KP_1 && k <= SDLK_KP_9) return VK_NUMPAD0 + 1 + (k - SDLK_KP_1);
    switch (k)
    {
    case SDLK_KP_0: return VK_NUMPAD0;
    case SDLK_RETURN: case SDLK_KP_ENTER: return VK_RETURN;
    case SDLK_ESCAPE: case SDLK_AC_BACK: return VK_ESCAPE;   // Android back button = Esc (game menu)
    case SDLK_BACKSPACE: return VK_BACK;
    case SDLK_TAB: return VK_TAB;
    case SDLK_SPACE: return VK_SPACE;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return VK_SHIFT;
    case SDLK_LCTRL: case SDLK_RCTRL: return VK_CONTROL;
    case SDLK_LALT: case SDLK_RALT: return VK_MENU;
    case SDLK_PAGEUP: return VK_PRIOR;
    case SDLK_PAGEDOWN: return VK_NEXT;
    case SDLK_HOME: return VK_HOME;
    case SDLK_END: return VK_END;
    case SDLK_LEFT: return VK_LEFT;
    case SDLK_RIGHT: return VK_RIGHT;
    case SDLK_UP: return VK_UP;
    case SDLK_DOWN: return VK_DOWN;
    case SDLK_INSERT: return VK_INSERT;
    case SDLK_DELETE: return VK_DELETE;
    case SDLK_PRINTSCREEN: return VK_SNAPSHOT;
    case SDLK_PAUSE: return VK_PAUSE;
    case SDLK_KP_PLUS: return VK_ADD;
    case SDLK_KP_MINUS: return VK_SUBTRACT;
    case SDLK_KP_MULTIPLY: return VK_MULTIPLY;
    case SDLK_KP_DIVIDE: return VK_DIVIDE;
    case SDLK_CAPSLOCK: return VK_CAPITAL;
    default: return 0;
    }
}

// UTF-8 text from SDL -> single-byte (Windows-1252 / Latin-1 range) WM_CHAR, as the ANSI client expects.
static void PostUtf8Chars(HWND h, const char* s)
{
    const unsigned char* p = (const unsigned char*)s;
    while (*p)
    {
        unsigned cp;
        if (*p < 0x80) { cp = *p++; }
        else if ((*p & 0xE0) == 0xC0 && p[1]) { cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
        else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) { cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3; }
        else { p++; while ((*p & 0xC0) == 0x80) p++; cp = '?'; }
        if (cp > 0xFF) cp = '?';
        PostMsg(h, WM_CHAR, cp, 1);
    }
}

static bool g_rightMode = false;
#if defined(__ANDROID__)
static int g_touchUi = 1;
#else
static int g_touchUi = 0;
#endif
extern "C" int MuPlatformTouchUi(void) { return g_touchUi; }
static int g_attackHeld = 0;
static bool g_stickHeld = false;
extern "C" int MuPlatformStickHeld(void) { return g_stickHeld; }
extern "C" int MuPlatformAttackHeld(int* skill) { if (skill) *skill = g_rightMode; return g_attackHeld; }

// A tap moves the cursor and presses the button at the same moment. The game picks the monster under the
// cursor once a frame, so the press would land before the monster is picked and the hero would walk
// instead of attacking. Presses from touch wait a little (and the releases after them keep their order).
struct DeferredButton { int vk; bool down; int x, y; Uint32 at; };
static std::vector<DeferredButton> g_deferred;
static const Uint32 kTouchPressDelay = 70;

static void MouseButton(HWND h, int vk, bool down, int gx, int gy)
{
    g_keyDown[vk] = down ? 1 : 0;
    UINT m;
    if (vk == VK_LBUTTON) m = down ? WM_LBUTTONDOWN : WM_LBUTTONUP;
    else if (vk == VK_RBUTTON) m = down ? WM_RBUTTONDOWN : WM_RBUTTONUP;
    else m = down ? WM_MBUTTONDOWN : WM_MBUTTONUP;
    PostMsg(h, m, MouseKeys(), MAKELPARAM(gx, gy));
}

static void FlushDeferredButtons(HWND h)
{
    Uint32 now = SDL_GetTicks();
    while (!g_deferred.empty() && (Sint32)(now - g_deferred.front().at) >= 0)
    {
        DeferredButton d = g_deferred.front();
        g_deferred.erase(g_deferred.begin());
        MouseButton(h, d.vk, d.down, d.x, d.y);
    }
}

static void TouchButton(HWND h, int vk, bool down)
{
    Uint32 at = SDL_GetTicks() + (down ? kTouchPressDelay : 0);
    if (!g_deferred.empty() && (Sint32)(g_deferred.back().at - at) > 0) at = g_deferred.back().at;
    g_deferred.push_back({ vk, down, g_mouseX, g_mouseY, at });
}

static void TranslateSdlEvent(const SDL_Event& e)
{
    if (!g_mainWindow) return;
    HWND h = (HWND)g_mainWindow;
    switch (e.type)
    {
    case SDL_QUIT:
        PostMsg(h, WM_CLOSE, 0, 0);
        break;
    case SDL_WINDOWEVENT:
        if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) PostMsg(h, WM_ACTIVATE, WA_ACTIVE, 0);
        else if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) PostMsg(h, WM_ACTIVATE, WA_INACTIVE, 0);
        break;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
    {
        int vk = SdlToVk(e.key.keysym.sym);
        if (!vk) break;
        bool down = e.type == SDL_KEYDOWN;
        g_keyDown[vk] = down ? 1 : 0;
        bool alt = vk == VK_MENU || (SDL_GetModState() & KMOD_ALT);
        UINT m = down ? (alt ? WM_SYSKEYDOWN : WM_KEYDOWN) : (alt ? WM_SYSKEYUP : WM_KEYUP);
        LPARAM l = 1 | (down ? 0 : (3u << 30)) | (e.key.repeat ? (1u << 30) : 0);
        PostMsg(h, m, vk, l);
        // Keys that produce a control character in Win32 (TranslateMessage).
        if (down && (vk == VK_RETURN || vk == VK_BACK || vk == VK_ESCAPE || vk == VK_TAB))
            PostMsg(h, WM_CHAR, vk == VK_RETURN ? '\r' : vk == VK_BACK ? '\b' : vk == VK_ESCAPE ? 27 : '\t', 1);
        break;
    }
    case SDL_TEXTINPUT:
        PostUtf8Chars(h, e.text.text);
        break;
    case SDL_MOUSEMOTION:
        if (e.motion.which == SDL_TOUCH_MOUSEID && g_fingers > 1) break;
        WindowToGame(e.motion.x, e.motion.y, &g_mouseX, &g_mouseY);
        PostMsg(h, WM_MOUSEMOVE, MouseKeys(), MAKELPARAM(g_mouseX, g_mouseY));
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    {
        if (e.button.which == SDL_TOUCH_MOUSEID && g_rightFromTouch) break;
        WindowToGame(e.button.x, e.button.y, &g_mouseX, &g_mouseY);
        int vk = e.button.button == SDL_BUTTON_LEFT ? VK_LBUTTON : e.button.button == SDL_BUTTON_RIGHT ? VK_RBUTTON : VK_MBUTTON;
        bool down = e.type == SDL_MOUSEBUTTONDOWN;
        // Skill mode of the phone controls (web/shell.html): a tap is the right button.
        bool touch = e.button.which == SDL_TOUCH_MOUSEID;
        if (touch && !g_touchUi) g_touchUi = 1;
        if (touch) PostMsg(h, WM_MOUSEMOVE, MouseKeys(), MAKELPARAM(g_mouseX, g_mouseY));
        if (vk == VK_LBUTTON && g_rightMode) vk = VK_RBUTTON;
        if (touch && vk != VK_MBUTTON) { TouchButton(h, vk, down); break; }
        if (vk == VK_LBUTTON && !down && g_keyDown[VK_RBUTTON] && !g_keyDown[VK_LBUTTON])
        {
            MouseButton(h, VK_RBUTTON, down, g_mouseX, g_mouseY);
            break;
        }
        if (down && e.button.clicks == 2 && vk == VK_LBUTTON)
            PostMsg(h, WM_LBUTTONDBLCLK, MouseKeys() | MK_LBUTTON, MAKELPARAM(g_mouseX, g_mouseY));
        else
            MouseButton(h, vk, down, g_mouseX, g_mouseY);
        break;
    }
    case SDL_MOUSEWHEEL:
        PostMsg(h, WM_MOUSEWHEEL, MAKELONG(MouseKeys(), (WORD)(short)(e.wheel.y * 120)), MAKELPARAM(g_mouseX, g_mouseY));
        break;
    // Touch: the first finger is the left button (SDL turns it into mouse events). A second finger
    // while the first is down is the right button (skills), held as long as the second finger stays.
    case SDL_FINGERDOWN:
        g_fingers++;
        if (g_fingers == 1) g_fingerDownTime = SDL_GetTicks();
        // Three fingers: show / hide the on-screen keyboard (login, chat).
        if (g_fingers == 3)
        {
            if (SDL_IsTextInputActive()) SDL_StopTextInput(); else SDL_StartTextInput();
        }
        if (g_fingers == 2 && !g_rightFromTouch)
        {
            g_rightFromTouch = true;
            if (g_keyDown[VK_LBUTTON]) MouseButton(h, VK_LBUTTON, false, g_mouseX, g_mouseY);
            MouseButton(h, VK_RBUTTON, true, g_mouseX, g_mouseY);
        }
        break;
    case SDL_FINGERUP:
        if (g_fingers > 0) g_fingers--;
        if (g_rightFromTouch && g_fingers <= 1)
        {
            MouseButton(h, VK_RBUTTON, false, g_mouseX, g_mouseY);
            if (g_fingers == 0) g_rightFromTouch = false;
        }
        if (g_fingers == 0) g_rightFromTouch = false;
        break;
    case SDL_APP_WILLENTERBACKGROUND:
        PostMsg(h, WM_ACTIVATE, WA_INACTIVE, 0);
        break;
    case SDL_APP_DIDENTERFOREGROUND:
        PostMsg(h, WM_ACTIVATE, WA_ACTIVE, 0);
        break;
    }
}

static void PollSockets(void)
{
    for (size_t i = 0; i < g_socks.size(); i++)
    {
        WinAsyncSock& a = g_socks[i];
        if (a.s == INVALID_SOCKET || a.events == 0) continue;
        int readable = 0, writable = 0, closed = 0;
        MuSockPoll(a.s, &readable, &writable, &closed);
        if (readable && (a.events & FD_READ))
        {
            // One FD_READ at a time, like Winsock: the next one is posted after the game has read.
            bool pending = false;
            for (auto& m : g_queue) if (m.message == a.msg && (SOCKET)m.wParam == a.s && WSAGETSELECTEVENT(m.lParam) == FD_READ) pending = true;
            if (!pending) PostMsg(a.hWnd, a.msg, a.s, WSAMAKESELECTREPLY(FD_READ, 0));
        }
        else if (closed)
        {
            // FD_CLOSE only once everything received has been read.
            if (a.events & FD_CLOSE) PostMsg(a.hWnd, a.msg, a.s, WSAMAKESELECTREPLY(FD_CLOSE, 0));
            a.events = 0;
            continue;
        }
        if (!writable) a.writeSent = false;
        else if (!a.writeSent)
        {
            a.writeSent = true;
            if (a.events & FD_WRITE) PostMsg(a.hWnd, a.msg, a.s, WSAMAKESELECTREPLY(FD_WRITE, 0));
        }
    }
}

#ifndef __EMSCRIPTEN__
WINEXTERN void MuSockPoll(int s, int* readable, int* writable, int* closed)
{
    *readable = *writable = *closed = 0;
    struct pollfd pfd = { s, POLLIN | POLLOUT, 0 };
    if (poll(&pfd, 1, 0) <= 0) return;
    if (pfd.revents & POLLOUT) *writable = 1;
    if (pfd.revents & POLLIN)
    {
        char c;
        int n = (int)::recv(s, &c, 1, MSG_PEEK);
        if (n > 0) *readable = 1;
        else if (n == 0) *closed = 1;
    }
    else if (pfd.revents & (POLLERR | POLLHUP)) *closed = 1;
}
#endif

// Called by send() wrappers when the socket would block: Winsock posts FD_WRITE again once writable.
WINEXTERN void MuSocketWouldBlock(SOCKET s)
{
    for (auto& a : g_socks) if (a.s == s) a.writeSent = false;
}

static void FireTimers(void)
{
    DWORD now = SDL_GetTicks();
    for (auto& t : g_timers)
    {
        if ((int)(now - t.next) >= 0)
        {
            t.next = now + t.interval;
            bool pending = false;
            for (auto& m : g_queue) if (m.message == WM_TIMER && m.wParam == t.id) pending = true;
            if (!pending) PostMsg(t.hWnd, WM_TIMER, t.id, 0);
        }
    }
}

static void Pump(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) TranslateSdlEvent(e);
    if (g_mainWindow && !g_deferred.empty()) FlushDeferredButtons((HWND)g_mainWindow);
    PollSockets();
    FireTimers();
}

// ---------------------------------------------------------------- window API
WINEXTERN ATOM RegisterClassA(const WNDCLASSA* wc) { g_classProc = wc->lpfnWndProc; return 1; }
WINEXTERN ATOM RegisterClassExA(const WNDCLASSEXA* wc) { g_classProc = wc->lpfnWndProc; return 1; }
WINEXTERN BOOL UnregisterClassA(LPCSTR, HINSTANCE) { return TRUE; }

WINEXTERN HWND CreateWindowExA(DWORD exStyle, LPCSTR, LPCSTR title, DWORD style, int, int, int w, int h,
                               HWND, HMENU, HINSTANCE, LPVOID)
{
    if (g_mainWindow) return (HWND)g_mainWindow;
    MuPlatformInit();
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
#ifdef __EMSCRIPTEN__
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);   // phones give 16 bits otherwise: z-fighting far away
#else
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
#endif
#ifdef __ANDROID__
    // gl4es runs the fixed pipeline of the game on GLES 2.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_ALLOW_HIGHDPI;
#else
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
#endif
    WinWindow* win = new WinWindow;
    win->proc = g_classProc;
    win->logicalW = w > 0 ? w : 640;
    win->logicalH = h > 0 ? h : 480;
    win->style = style;
    win->exStyle = exStyle;
    win->title = title ? title : "MU";
    win->sdl = SDL_CreateWindow(win->title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, win->logicalW, win->logicalH, flags);
    if (!win->sdl)
    {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        delete win;
        return NULL;
    }
    g_mainWindow = win;
#if defined(__ANDROID__)
    // The on-screen keyboard is opened with a three-finger tap (see SDL_FINGERDOWN).
    SDL_StopTextInput();
#else
    SDL_StartTextInput();
#endif
    if (win->proc) win->proc((HWND)win, WM_CREATE, 0, 0);
    return (HWND)win;
}

WINEXTERN BOOL DestroyWindow(HWND h)
{
    WinWindow* w = (WinWindow*)h;
    if (!w) return FALSE;
    if (w->proc) w->proc(h, WM_DESTROY, 0, 0);
    return TRUE;
}

WINEXTERN BOOL ShowWindow(HWND h, int cmd)
{
    WinWindow* w = (WinWindow*)h;
    if (!w || !w->sdl) return FALSE;
    if (cmd == SW_HIDE) SDL_HideWindow(w->sdl);
    else if (cmd == SW_MINIMIZE || cmd == SW_SHOWMINIMIZED) SDL_MinimizeWindow(w->sdl);
    else { SDL_ShowWindow(w->sdl); if (cmd == SW_RESTORE) SDL_RestoreWindow(w->sdl); }
    return TRUE;
}

WINEXTERN BOOL UpdateWindow(HWND) { return TRUE; }
WINEXTERN BOOL IsWindow(HWND h) { return h != NULL && (WinWindow*)h == g_mainWindow; }
WINEXTERN BOOL IsIconic(HWND h)
{
    WinWindow* w = (WinWindow*)h;
    return w && w->sdl && (SDL_GetWindowFlags(w->sdl) & SDL_WINDOW_MINIMIZED) ? TRUE : FALSE;
}
WINEXTERN BOOL IsZoomed(HWND h)
{
    WinWindow* w = (WinWindow*)h;
    return w && w->sdl && (SDL_GetWindowFlags(w->sdl) & SDL_WINDOW_MAXIMIZED) ? TRUE : FALSE;
}
WINEXTERN BOOL IsWindowVisible(HWND h) { return IsWindow(h); }
WINEXTERN HWND SetFocus(HWND h) { return h; }
WINEXTERN HWND GetFocus(void) { return (HWND)g_mainWindow; }
WINEXTERN HWND GetActiveWindow(void) { return (HWND)g_mainWindow; }
// The game only reads keys and runs the frame while its window is in front: on a phone it always is,
// unless the app is in the background (then SDL stops delivering events anyway).
WINEXTERN HWND GetForegroundWindow(void) { return (HWND)g_mainWindow; }
WINEXTERN BOOL SetForegroundWindow(HWND) { return TRUE; }
WINEXTERN HWND SetActiveWindow(HWND h) { return h; }
WINEXTERN HWND FindWindowA(LPCSTR, LPCSTR) { return NULL; }
WINEXTERN BOOL SetWindowTextA(HWND h, LPCSTR s)
{
    WinWindow* w = (WinWindow*)h;
    if (w && w->sdl) SDL_SetWindowTitle(w->sdl, s ? s : "");
    return TRUE;
}
WINEXTERN int GetWindowTextA(HWND h, LPSTR s, int n)
{
    WinWindow* w = (WinWindow*)h;
    if (!w || n <= 0) return 0;
    lstrcpynA(s, w->title.c_str(), n);
    return (int)strlen(s);
}
WINEXTERN BOOL GetClientRect(HWND h, LPRECT r)
{
    int lw, lh;
    MuPlatformGetLogicalSize(&lw, &lh);
    SetRect(r, 0, 0, lw, lh);
    return TRUE;
}
WINEXTERN BOOL GetWindowRect(HWND h, LPRECT r) { return GetClientRect(h, r); }
WINEXTERN BOOL AdjustWindowRect(LPRECT, DWORD, BOOL) { return TRUE; }
WINEXTERN BOOL AdjustWindowRectEx(LPRECT, DWORD, BOOL, DWORD) { return TRUE; }
static void SetLogical(HWND h, int cx, int cy)
{
    WinWindow* w = (WinWindow*)h;
    if (!w || cx <= 0 || cy <= 0) return;
    w->logicalW = cx;
    w->logicalH = cy;
#ifndef __ANDROID__
    SDL_SetWindowSize(w->sdl, cx, cy);
#endif
}
WINEXTERN BOOL MoveWindow(HWND h, int, int, int cx, int cy, BOOL) { SetLogical(h, cx, cy); return TRUE; }
WINEXTERN BOOL SetWindowPos(HWND h, HWND, int, int, int cx, int cy, UINT flags)
{
    if (!(flags & SWP_NOSIZE)) SetLogical(h, cx, cy);
    return TRUE;
}
WINEXTERN LONG GetWindowLongA(HWND h, int i)
{
    WinWindow* w = (WinWindow*)h;
    if (!w) return 0;
    if (i == GWL_STYLE) return (LONG)w->style;
    if (i == GWL_EXSTYLE) return (LONG)w->exStyle;
    if (i == GWLP_USERDATA) return w->userData;
    return 0;
}
WINEXTERN LONG SetWindowLongA(HWND h, int i, LONG v)
{
    WinWindow* w = (WinWindow*)h;
    if (!w) return 0;
    LONG old = GetWindowLongA(h, i);
    if (i == GWL_STYLE) w->style = (DWORD)v;
    else if (i == GWL_EXSTYLE) w->exStyle = (DWORD)v;
    else if (i == GWLP_USERDATA) w->userData = v;
    return old;
}
WINEXTERN LRESULT DefWindowProcA(HWND h, UINT m, WPARAM, LPARAM)
{
    if (m == WM_CLOSE) DestroyWindow(h);
    return 0;
}
WINEXTERN LRESULT CallWindowProcA(WNDPROC p, HWND h, UINT m, WPARAM w, LPARAM l) { return p ? p(h, m, w, l) : 0; }
WINEXTERN LRESULT SendMessageA(HWND h, UINT m, WPARAM w, LPARAM l)
{
    WinWindow* win = (WinWindow*)h;
    if (!win || !win->proc) return 0;
    return win->proc(h, m, w, l);
}
WINEXTERN BOOL PostMessageA(HWND h, UINT m, WPARAM w, LPARAM l) { PostMsg(h, m, w, l); return TRUE; }
WINEXTERN void PostQuitMessage(int code) { g_quitPosted = true; g_quitCode = code; }

static bool TakeMessage(LPMSG msg, UINT remove)
{
    if (g_queue.empty())
    {
        if (g_quitPosted)
        {
            memset(msg, 0, sizeof(*msg));
            msg->message = WM_QUIT;
            msg->wParam = g_quitCode;
            if (remove & PM_REMOVE) g_quitPosted = false;
            return true;
        }
        return false;
    }
    *msg = g_queue.front();
    if (remove & PM_REMOVE) g_queue.pop_front();
    return true;
}

WINEXTERN BOOL PeekMessageA(LPMSG msg, HWND, UINT, UINT, UINT remove)
{
#ifdef __EMSCRIPTEN__
    // Loops that only peek messages (loading, waiting for the server) must also let the browser run.
    static Uint32 lastYield = 0;
    if (SDL_GetTicks() - lastYield > 30) { lastYield = SDL_GetTicks(); emscripten_sleep(0); }
#endif
    Pump();
    return TakeMessage(msg, remove) ? TRUE : FALSE;
}
WINEXTERN BOOL GetMessageA(LPMSG msg, HWND, UINT, UINT)
{
    for (;;)
    {
        Pump();
        if (TakeMessage(msg, PM_REMOVE)) return msg->message == WM_QUIT ? FALSE : TRUE;
#ifdef __EMSCRIPTEN__
        emscripten_sleep(5);
#else
        SDL_WaitEventTimeout(NULL, 5);
#endif
    }
}
WINEXTERN BOOL TranslateMessage(const MSG*) { return TRUE; }   // WM_CHAR comes from SDL_TEXTINPUT
WINEXTERN LRESULT DispatchMessageA(const MSG* msg)
{
    WinWindow* w = (WinWindow*)msg->hwnd;
    if (!w) w = g_mainWindow;
    if (!w || !w->proc) return 0;
    return w->proc((HWND)w, msg->message, msg->wParam, msg->lParam);
}
#ifdef __EMSCRIPTEN__
WINEXTERN BOOL WaitMessage(void) { emscripten_sleep(10); return TRUE; }
WINEXTERN DWORD MsgWaitForMultipleObjects(DWORD, const HANDLE*, BOOL, DWORD ms, DWORD)
{
    if (g_queue.empty()) emscripten_sleep(ms == INFINITE ? 10 : (int)SDL_min(ms, 10u));
    return 0;
}
#else
WINEXTERN BOOL WaitMessage(void) { SDL_WaitEventTimeout(NULL, 10); return TRUE; }
WINEXTERN DWORD MsgWaitForMultipleObjects(DWORD, const HANDLE*, BOOL, DWORD ms, DWORD)
{
    if (!g_queue.empty()) return 0;
    SDL_WaitEventTimeout(NULL, ms == INFINITE ? 10 : (int)SDL_min(ms, 10u));
    return 0;
}
#endif
WINEXTERN UINT_PTR SetTimer(HWND h, UINT_PTR id, UINT elapse, TIMERPROC)
{
    for (auto& t : g_timers)
        if (t.id == id) { t.interval = elapse; t.next = SDL_GetTicks() + elapse; return id; }
    g_timers.push_back({ h, id, elapse, SDL_GetTicks() + elapse });
    return id;
}
WINEXTERN BOOL KillTimer(HWND, UINT_PTR id)
{
    for (size_t i = 0; i < g_timers.size(); i++)
        if (g_timers[i].id == id) { g_timers.erase(g_timers.begin() + i); return TRUE; }
    return FALSE;
}
WINEXTERN int MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT type)
{
    SDL_Log("MessageBox: %s: %s", caption ? caption : "", text ? text : "");
    SDL_ShowSimpleMessageBox((type & 0x10) ? SDL_MESSAGEBOX_ERROR : SDL_MESSAGEBOX_INFORMATION,
                             caption ? caption : "MU", text ? text : "", g_mainWindow ? g_mainWindow->sdl : NULL);
    return (type & 0xF) == MB_YESNO ? IDYES : IDOK;
}
WINEXTERN SHORT GetAsyncKeyState(int vk)
{
    if (vk < 0 || vk > 255) return 0;
    if (vk == VK_LSHIFT || vk == VK_RSHIFT) vk = VK_SHIFT;
    if (vk == VK_LCONTROL || vk == VK_RCONTROL) vk = VK_CONTROL;
    return g_keyDown[vk] ? (SHORT)0x8000 : 0;
}
WINEXTERN SHORT GetKeyState(int vk) { return GetAsyncKeyState(vk); }
WINEXTERN BOOL GetCursorPos(LPPOINT p) { p->x = g_mouseX; p->y = g_mouseY; return TRUE; }
WINEXTERN BOOL SetCursorPos(int x, int y) { g_mouseX = x; g_mouseY = y; return TRUE; }
WINEXTERN BOOL ScreenToClient(HWND, LPPOINT) { return TRUE; }   // screen == client: one full-screen window
WINEXTERN BOOL ClientToScreen(HWND, LPPOINT) { return TRUE; }
WINEXTERN int ShowCursor(BOOL show)
{
    g_cursorShow += show ? 1 : -1;
#ifndef __ANDROID__
    SDL_ShowCursor(g_cursorShow >= 0 ? SDL_ENABLE : SDL_DISABLE);
#endif
    return g_cursorShow;
}
WINEXTERN HCURSOR SetCursor(HCURSOR c) { return c; }
WINEXTERN HCURSOR LoadCursorA(HINSTANCE, LPCSTR) { return (HCURSOR)1; }
WINEXTERN HICON LoadIconA(HINSTANCE, LPCSTR) { return (HICON)1; }
WINEXTERN HANDLE LoadImageA(HINSTANCE, LPCSTR, UINT, int, int, UINT) { return NULL; }
WINEXTERN HWND SetCapture(HWND h) { return h; }
WINEXTERN BOOL ReleaseCapture(void) { return TRUE; }
WINEXTERN BOOL ClipCursor(const RECT*) { return TRUE; }
WINEXTERN int GetSystemMetrics(int i)
{
    SDL_DisplayMode dm;
    MuPlatformInit();
    if (SDL_GetDesktopDisplayMode(0, &dm) != 0) { dm.w = 1280; dm.h = 720; }
    switch (i)
    {
    case SM_CXSCREEN: return dm.w;
    case SM_CYSCREEN: return dm.h;
    case SM_CXICON: case SM_CYICON: return 32;
    case SM_CXSMICON: case SM_CYSMICON: return 16;
    default: return 0;
    }
}
WINEXTERN BOOL SystemParametersInfoA(UINT, UINT, PVOID, UINT) { return TRUE; }
WINEXTERN LONG ChangeDisplaySettingsA(LPDEVMODEA, DWORD) { return DISP_CHANGE_SUCCESSFUL; }
WINEXTERN BOOL EnumDisplaySettingsA(LPCSTR, DWORD mode, LPDEVMODEA dm)
{
    // The game builds its resolution list from here: offer the classic 4:3 sizes it knows.
    static const int sizes[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 1024 } };
    int n = (int)(sizeof(sizes) / sizeof(sizes[0]));
    int idx = mode == ENUM_CURRENT_SETTINGS || mode == ENUM_REGISTRY_SETTINGS ? 2 : (int)mode;
    if (idx < 0 || idx >= n) return FALSE;
    memset(dm, 0, sizeof(*dm));
    dm->dmSize = sizeof(*dm);
    dm->dmPelsWidth = sizes[idx][0];
    dm->dmPelsHeight = sizes[idx][1];
    dm->dmBitsPerPel = 32;
    dm->dmDisplayFrequency = 60;
    dm->dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY;
    return TRUE;
}
WINEXTERN BOOL InvalidateRect(HWND, const RECT*, BOOL) { return TRUE; }
WINEXTERN BOOL ValidateRect(HWND, const RECT*) { return TRUE; }
WINEXTERN BOOL FlashWindow(HWND, BOOL) { return TRUE; }
WINEXTERN HINSTANCE GetModuleHandleA(LPCSTR) { return (HINSTANCE)1; }
WINEXTERN UINT RegisterWindowMessageA(LPCSTR) { static UINT n = 0xC000; return n++; }
WINEXTERN BOOL RegisterHotKey(HWND, int, UINT, UINT) { return TRUE; }
WINEXTERN BOOL UnregisterHotKey(HWND, int) { return TRUE; }

// ---------------------------------------------------------------- WGL
WINEXTERN int ChoosePixelFormat(HDC, const PIXELFORMATDESCRIPTOR*) { return 1; }
WINEXTERN BOOL SetPixelFormat(HDC, int, const PIXELFORMATDESCRIPTOR*) { return TRUE; }
WINEXTERN int DescribePixelFormat(HDC, int, UINT, LPPIXELFORMATDESCRIPTOR pfd)
{
    if (pfd) { pfd->cColorBits = 32; pfd->cDepthBits = 16; pfd->cStencilBits = 0; }
    return 1;
}
WINEXTERN HGLRC wglCreateContext(HDC)
{
    if (!g_mainWindow) return NULL;
    if (!g_glContext)
    {
        g_glContext = SDL_GL_CreateContext(g_mainWindow->sdl);
        if (!g_glContext) { SDL_Log("SDL_GL_CreateContext failed: %s", SDL_GetError()); return NULL; }
        SDL_GL_SetSwapInterval(1);
        MuPlatformGlInit();
    }
    return (HGLRC)g_glContext;
}
WINEXTERN BOOL wglMakeCurrent(HDC, HGLRC rc)
{
    if (!g_mainWindow) return FALSE;
    if (rc == NULL) return TRUE;
    return SDL_GL_MakeCurrent(g_mainWindow->sdl, (SDL_GLContext)rc) == 0 ? TRUE : FALSE;
}
WINEXTERN BOOL wglDeleteContext(HGLRC) { return TRUE; }   // kept for the life of the app (Android loses it on exit only)
WINEXTERN void* wglGetProcAddress(LPCSTR name) { return SDL_GL_GetProcAddress(name); }
WINEXTERN BOOL SwapBuffers(HDC)
{
    if (!g_mainWindow) return FALSE;
    MuPlatformBeforeSwap();
    SDL_GL_SwapWindow(g_mainWindow->sdl);
#ifdef __EMSCRIPTEN__
    // The game loop never returns to the browser: give it the frame here (ASYNCIFY).
    emscripten_sleep(0);
#endif
    return TRUE;
}

// ---------------------------------------------------------------- IME (none)
WINEXTERN HIMC ImmGetContext(HWND) { return (HIMC)1; }
WINEXTERN BOOL ImmReleaseContext(HWND, HIMC) { return TRUE; }
WINEXTERN BOOL ImmGetConversionStatus(HIMC, LPDWORD c, LPDWORD s) { if (c) *c = 0; if (s) *s = 0; return TRUE; }
WINEXTERN BOOL ImmSetConversionStatus(HIMC, DWORD, DWORD) { return TRUE; }
WINEXTERN BOOL ImmSetCompositionWindow(HIMC, LPCOMPOSITIONFORM) { return TRUE; }
WINEXTERN LONG ImmGetCompositionStringA(HIMC, DWORD, LPVOID, DWORD) { return 0; }
WINEXTERN HWND ImmGetDefaultIMEWnd(HWND h) { return h; }
WINEXTERN BOOL ImmSetOpenStatus(HIMC, BOOL) { return TRUE; }
WINEXTERN BOOL ImmGetOpenStatus(HIMC) { return FALSE; }

// ---------------------------------------------------------------- Winsock
WINEXTERN int WSAStartup(WORD ver, LPWSADATA d)
{
    if (d) { memset(d, 0, sizeof(*d)); d->wVersion = ver; d->wHighVersion = ver; d->iMaxSockets = 256; }
    return 0;
}
WINEXTERN int WSACleanup(void) { return 0; }
WINEXTERN int WSAGetLastError(void) { return errno; }
WINEXTERN int WSAAsyncSelect(SOCKET s, HWND h, UINT msg, LONG events)
{
#ifndef __EMSCRIPTEN__
    int fl = fcntl(s, F_GETFL, 0);
    fcntl(s, F_SETFL, fl | O_NONBLOCK);
#endif
    for (auto& a : g_socks)
        if (a.s == s) { a.hWnd = h; a.msg = msg; a.events = events; a.writeSent = false; return 0; }
    g_socks.push_back({ s, h, msg, events, true, false });
    return 0;
}
WINEXTERN void MuSocketClosed(SOCKET s)
{
    for (size_t i = 0; i < g_socks.size(); i++)
        if (g_socks[i].s == s) { g_socks.erase(g_socks.begin() + i); return; }
}

#ifdef __EMSCRIPTEN__
// Phone keyboards in the browser send no usable key events: web/shell.html reads its hidden text field
// and passes the typed characters and the Enter / Tab / Backspace keys here.
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebChar(int ch)
{
    if (g_mainWindow) PostMsg((HWND)g_mainWindow, WM_CHAR, (WPARAM)(ch & 0xFF), 1);
}
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebRightMode(int on) { g_rightMode = on != 0; }
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebTouchUi(int on) { g_touchUi = on; }
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebAttack(int down) { g_attackHeld = down; }
// Touch on the game while web/shell.html shows it turned on its side: u, v are 0..1 across the picture.
// kind: 0 move, 1 / 2 left down / up, 3 / 4 right down / up.
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebPointer(float u, float v, int kind)
{
    if (!g_mainWindow) return;
    HWND h = (HWND)g_mainWindow;
    int lw, lh;
    MuPlatformGetLogicalSize(&lw, &lh);
    g_mouseX = SDL_clamp((int)(u * lw), 0, lw - 1);
    g_mouseY = SDL_clamp((int)(v * lh), 0, lh - 1);
    PostMsg(h, WM_MOUSEMOVE, MouseKeys(), MAKELPARAM(g_mouseX, g_mouseY));
    if (kind == 0) return;
    int vk = kind <= 2 ? VK_LBUTTON : VK_RBUTTON;
    if (vk == VK_LBUTTON && g_rightMode) vk = VK_RBUTTON;
    TouchButton(h, vk, kind == 1 || kind == 3);
}
// Joystick of the phone controls: dx, dy in -1..1. The game walks where the mouse is held, so the
// cursor is put at that direction from the hero (near the middle of the screen) with the left button down.
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebStick(int active, float dx, float dy)
{
    if (!g_mainWindow) return;
    HWND h = (HWND)g_mainWindow;
    static bool held = false;
    int lw, lh;
    MuPlatformGetLogicalSize(&lw, &lh);
    if (active)
    {
        int x = (int)(lw * 0.5f + dx * lh * 0.30f), y = (int)(lh * 0.40f + dy * lh * 0.30f);
        g_mouseX = SDL_clamp(x, 0, lw - 1); g_mouseY = SDL_clamp(y, 0, lh - 1);
        PostMsg(h, WM_MOUSEMOVE, MouseKeys(), MAKELPARAM(g_mouseX, g_mouseY));
        if (!held) { held = true; MouseButton(h, VK_LBUTTON, true, g_mouseX, g_mouseY); }
        g_stickHeld = true;
    }
    else if (held)
    {
        held = false;
        g_stickHeld = false;
        MouseButton(h, VK_LBUTTON, false, g_mouseX, g_mouseY);
    }
}
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebKey(int vk, int down)
{
    if (!g_mainWindow || vk <= 0 || vk > 255) return;
    HWND h = (HWND)g_mainWindow;
    g_keyDown[vk] = down ? 1 : 0;
    PostMsg(h, down ? WM_KEYDOWN : WM_KEYUP, vk, down ? 1 : (1 | (3u << 30)));
    if (down && (vk == VK_RETURN || vk == VK_BACK || vk == VK_TAB))
        PostMsg(h, WM_CHAR, vk == VK_RETURN ? '\r' : vk == VK_BACK ? '\b' : '\t', 1);
}
#endif
