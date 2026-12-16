// Win32 files, paths, ini, registry, time and small system calls on POSIX + SDL2.
#include <windows.h>
#include <SDL.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <dirent.h>
#include <unistd.h>
#include <fnmatch.h>
#include <string>
#include <vector>
#include <map>
#include "mu_platform.h"

#undef fopen

static DWORD g_lastError = 0;
#ifdef __EMSCRIPTEN__
WINEXTERN void MuWebFsInit(const char* root);
WINEXTERN void MuWebResolve(const char* root, const char* rel, char* out, size_t outSize);
#endif
static std::string g_dataRoot;
static bool g_sdlInit = false;

// ---------------------------------------------------------------- init / data root
WINEXTERN void MuPlatformInit(void)
{
    if (g_sdlInit) return;
    g_sdlInit = true;
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "1");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER | SDL_INIT_EVENTS) != 0)
        SDL_Log("SDL_Init failed: %s", SDL_GetError());

    const char* env = getenv("MU_DATA");
    if (env && *env) g_dataRoot = env;
#ifdef __EMSCRIPTEN__
    g_dataRoot = "/mu";
    MuWebFsInit(g_dataRoot.c_str());
#endif
#ifdef __ANDROID__
    // The client files (the Data folder, Settings.ini, main.exe) are copied by the user to the MU95 folder
    // of the phone's storage (needs "All files access", asked by MainActivity), or else to
    // Android/data/<package>/files.
    if (g_dataRoot.empty())
    {
        struct stat st;
        const char* shared = "/storage/emulated/0/MU95";
        std::string probe = std::string(shared) + "/Data";
        if (stat(probe.c_str(), &st) == 0 && access(probe.c_str(), R_OK) == 0) g_dataRoot = shared;
        else if (const char* ext = SDL_AndroidGetExternalStoragePath()) g_dataRoot = ext;
    }
#endif
    if (g_dataRoot.empty())
    {
        char cwd[1024];
        g_dataRoot = getcwd(cwd, sizeof(cwd)) ? cwd : ".";
    }
    while (g_dataRoot.size() > 1 && g_dataRoot.back() == '/') g_dataRoot.pop_back();
    chdir(g_dataRoot.c_str());
    SDL_Log("MU data root: %s", g_dataRoot.c_str());
}

WINEXTERN const char* MuPlatformDataRoot(void)
{
    MuPlatformInit();
    return g_dataRoot.c_str();
}

// ---------------------------------------------------------------- paths
// Find a name in a directory without regard to case (Windows file names are case-insensitive, the
// client asks for "Data\\Player\\Player.bmd" while the folder may hold "player.BMD").
static bool FindCaseInsensitive(const std::string& dir, const std::string& name, std::string& found)
{
    static std::map<std::string, std::vector<std::string>> cache;
    auto it = cache.find(dir);
    if (it == cache.end())
    {
        std::vector<std::string> names;
        if (DIR* d = opendir(dir.empty() ? "." : dir.c_str()))
        {
            while (struct dirent* e = readdir(d)) names.push_back(e->d_name);
            closedir(d);
        }
        it = cache.emplace(dir, names).first;
    }
    for (auto& n : it->second)
        if (strcasecmp(n.c_str(), name.c_str()) == 0) { found = n; return true; }
    return false;
}

WINEXTERN const char* WinPathToHost(const char* winPath, char* out, size_t outSize)
{
    MuPlatformInit();
    std::string p = winPath ? winPath : "";
    for (auto& c : p) if (c == '\\') c = '/';
    while (p.compare(0, 2, "./") == 0) p.erase(0, 2);
    // Drive letters of the Windows build ("C:/...") have no meaning here.
    if (p.size() > 2 && p[1] == ':' && p[2] == '/') p.erase(0, 3);

#ifdef __EMSCRIPTEN__
    // Absolute paths inside the data root (GetModuleFileName, GetCurrentDirectory) are resolved like relative ones.
    if (p.compare(0, g_dataRoot.size() + 1, g_dataRoot + "/") == 0) p.erase(0, g_dataRoot.size() + 1);
    if (p.empty() || p[0] != '/')
    {
        MuWebResolve(g_dataRoot.c_str(), p.c_str(), out, outSize);
        return out;
    }
#endif
    std::string base = (!p.empty() && p[0] == '/') ? "" : g_dataRoot;
    std::string result = base;
    size_t pos = 0;
    while (pos <= p.size())
    {
        size_t next = p.find('/', pos);
        if (next == std::string::npos) next = p.size();
        std::string part = p.substr(pos, next - pos);
        pos = next + 1;
        if (part.empty() || part == ".") { if (next == p.size()) break; continue; }
        std::string dir = result.empty() ? "/" : result;
        std::string candidate = (result.empty() || result == "/" ? "/" : result + "/") + part;
        struct stat st;
        if (stat(candidate.c_str(), &st) != 0)
        {
            std::string real;
            if (FindCaseInsensitive(dir, part, real)) candidate = (result.empty() || result == "/" ? "/" : result + "/") + real;
        }
        result = candidate;
        if (next == p.size()) break;
    }
    if (result.empty()) result = ".";
    snprintf(out, outSize, "%s", result.c_str());
    return out;
}

WINEXTERN FILE* WinFopen(const char* name, const char* mode)
{
    char host[1024];
    WinPathToHost(name, host, sizeof(host));
    FILE* f = fopen(host, mode);
    if (!f && strchr(mode, 'r') == NULL)
    {
        // A file being written: forget the cached listing of its folder so it is found later.
    }
    return f;
}

// ---------------------------------------------------------------- files
struct WinFile { FILE* f; };

WINEXTERN HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD disp, DWORD, HANDLE)
{
    char host[1024];
    WinPathToHost(name, host, sizeof(host));
    struct stat st;
    bool exists = stat(host, &st) == 0;
    const char* mode = "rb";
    bool write = (access & GENERIC_WRITE) != 0;
    switch (disp)
    {
    case CREATE_NEW: if (exists) { g_lastError = ERROR_ALREADY_EXISTS; return INVALID_HANDLE_VALUE; } mode = "w+b"; break;
    case CREATE_ALWAYS: mode = "w+b"; break;
    case OPEN_EXISTING: if (!exists) { g_lastError = ERROR_FILE_NOT_FOUND; return INVALID_HANDLE_VALUE; } mode = write ? "r+b" : "rb"; break;
    case OPEN_ALWAYS: mode = exists ? (write ? "r+b" : "rb") : "w+b"; break;
    case TRUNCATE_EXISTING: mode = "w+b"; break;
    }
    FILE* f = fopen(host, mode);
    if (!f) { g_lastError = ERROR_FILE_NOT_FOUND; return INVALID_HANDLE_VALUE; }
    WinFile* wf = new WinFile{ f };
    return (HANDLE)wf;
}
WINEXTERN BOOL ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD read, LPOVERLAPPED)
{
    if (!h || h == INVALID_HANDLE_VALUE) return FALSE;
    size_t r = fread(buf, 1, n, ((WinFile*)h)->f);
    if (read) *read = (DWORD)r;
    return TRUE;
}
WINEXTERN BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD written, LPOVERLAPPED)
{
    if (!h || h == INVALID_HANDLE_VALUE) return FALSE;
    size_t w = fwrite(buf, 1, n, ((WinFile*)h)->f);
    if (written) *written = (DWORD)w;
    return w == n;
}
WINEXTERN BOOL CloseHandle(HANDLE h)
{
    if (!h || h == INVALID_HANDLE_VALUE) return FALSE;
    // Only file handles come here (CreateMutex / CreateEvent return a static non-file marker).
    if (h == (HANDLE)&g_lastError) return TRUE;
    fclose(((WinFile*)h)->f);
    delete (WinFile*)h;
    return TRUE;
}
WINEXTERN DWORD GetFileSize(HANDLE h, LPDWORD high)
{
    if (high) *high = 0;
    if (!h || h == INVALID_HANDLE_VALUE) return INVALID_FILE_SIZE;
    FILE* f = ((WinFile*)h)->f;
    long cur = ftell(f);
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, cur, SEEK_SET);
    return (DWORD)size;
}
WINEXTERN DWORD SetFilePointer(HANDLE h, LONG dist, LONG* high, DWORD method)
{
    if (high) *high = 0;
    if (!h || h == INVALID_HANDLE_VALUE) return INVALID_SET_FILE_POINTER;
    FILE* f = ((WinFile*)h)->f;
    fseek(f, dist, method == FILE_BEGIN ? SEEK_SET : method == FILE_CURRENT ? SEEK_CUR : SEEK_END);
    return (DWORD)ftell(f);
}
WINEXTERN BOOL FlushFileBuffers(HANDLE h) { if (h && h != INVALID_HANDLE_VALUE) fflush(((WinFile*)h)->f); return TRUE; }
WINEXTERN BOOL DeleteFileA(LPCSTR name) { char host[1024]; WinPathToHost(name, host, sizeof(host)); return unlink(host) == 0; }
WINEXTERN BOOL CopyFileA(LPCSTR a, LPCSTR b, BOOL failIfExists)
{
    char ha[1024], hb[1024];
    WinPathToHost(a, ha, sizeof(ha));
    WinPathToHost(b, hb, sizeof(hb));
    struct stat st;
    if (failIfExists && stat(hb, &st) == 0) return FALSE;
    FILE* in = fopen(ha, "rb");
    if (!in) return FALSE;
    FILE* out = fopen(hb, "wb");
    if (!out) { fclose(in); return FALSE; }
    char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) fwrite(buf, 1, n, out);
    fclose(in);
    fclose(out);
    return TRUE;
}
WINEXTERN BOOL CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES)
{
    char host[1024];
    WinPathToHost(name, host, sizeof(host));
    return mkdir(host, 0755) == 0;
}
WINEXTERN DWORD GetFileAttributesA(LPCSTR name)
{
    char host[1024];
    WinPathToHost(name, host, sizeof(host));
    struct stat st;
    if (stat(host, &st) != 0) return INVALID_FILE_ATTRIBUTES;
    return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}

struct WinFind { std::vector<std::string> names; size_t next; std::string dir; };
static void FillFind(WinFind* f, LPWIN32_FIND_DATAA fd)
{
    memset(fd, 0, sizeof(*fd));
    const std::string& n = f->names[f->next++];
    snprintf(fd->cFileName, sizeof(fd->cFileName), "%s", n.c_str());
    struct stat st;
    std::string full = f->dir + "/" + n;
    if (stat(full.c_str(), &st) == 0)
    {
        fd->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
        fd->nFileSizeLow = (DWORD)st.st_size;
    }
}
WINEXTERN HANDLE FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA fd)
{
    std::string p = pattern;
    for (auto& c : p) if (c == '\\') c = '/';
    size_t slash = p.rfind('/');
    std::string dir = slash == std::string::npos ? "" : p.substr(0, slash);
    std::string mask = slash == std::string::npos ? p : p.substr(slash + 1);
    char host[1024];
    WinPathToHost(dir.empty() ? "." : dir.c_str(), host, sizeof(host));
    WinFind* f = new WinFind;
    f->next = 0;
    f->dir = host;
    if (DIR* d = opendir(host))
    {
        while (struct dirent* e = readdir(d))
            if (fnmatch(mask.c_str(), e->d_name, FNM_CASEFOLD) == 0) f->names.push_back(e->d_name);
        closedir(d);
    }
    if (f->names.empty()) { delete f; return INVALID_HANDLE_VALUE; }
    FillFind(f, fd);
    return (HANDLE)f;
}
WINEXTERN BOOL FindNextFileA(HANDLE h, LPWIN32_FIND_DATAA fd)
{
    WinFind* f = (WinFind*)h;
    if (!f || h == INVALID_HANDLE_VALUE || f->next >= f->names.size()) return FALSE;
    FillFind(f, fd);
    return TRUE;
}
WINEXTERN BOOL FindClose(HANDLE h) { if (h && h != INVALID_HANDLE_VALUE) delete (WinFind*)h; return TRUE; }
WINEXTERN DWORD GetCurrentDirectoryA(DWORD n, LPSTR buf)
{
    snprintf(buf, n, "%s", MuPlatformDataRoot());
    return (DWORD)strlen(buf);
}
WINEXTERN BOOL SetCurrentDirectoryA(LPCSTR) { return TRUE; }
// The client opens its own exe (CheckSum, version). There is no main.exe on the phone: the path given
// is the one in the data folder, so a copied main.exe is found there if the server needs it.
WINEXTERN DWORD GetModuleFileNameA(HMODULE, LPSTR buf, DWORD n)
{
    snprintf(buf, n, "%s/main.exe", MuPlatformDataRoot());
    return (DWORD)strlen(buf);
}
WINEXTERN DWORD GetFullPathNameA(LPCSTR name, DWORD n, LPSTR buf, LPSTR* filePart)
{
    WinPathToHost(name, buf, n);
    if (filePart) { char* s = strrchr(buf, '/'); *filePart = s ? s + 1 : buf; }
    return (DWORD)strlen(buf);
}
WINEXTERN UINT GetSystemDirectoryA(LPSTR buf, UINT n) { snprintf(buf, n, "%s", MuPlatformDataRoot()); return (UINT)strlen(buf); }
WINEXTERN UINT GetWindowsDirectoryA(LPSTR buf, UINT n) { return GetSystemDirectoryA(buf, n); }
static char g_cmdLine[512] = "main.exe";
WINEXTERN LPSTR GetCommandLineA(void) { return g_cmdLine; }
WINEXTERN void MuPlatformSetCommandLine(const char* s) { snprintf(g_cmdLine, sizeof(g_cmdLine), "%s", s); }
WINEXTERN UINT WinExec(LPCSTR, UINT) { return 0; }
WINEXTERN HINSTANCE ShellExecuteA(HWND, LPCSTR, LPCSTR file, LPCSTR, LPCSTR, int)
{
    if (file && (strncmp(file, "http", 4) == 0)) SDL_OpenURL(file);
    return (HINSTANCE)33;
}

// ---------------------------------------------------------------- ini
static std::string Trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
typedef std::vector<std::pair<std::string, std::vector<std::pair<std::string, std::string>>>> IniData;
static IniData IniLoad(const char* file)
{
    IniData d;
    FILE* f = WinFopen(file, "rb");
    if (!f) return d;
    char line[1024];
    while (fgets(line, sizeof(line), f))
    {
        std::string l = Trim(line);
        if (l.empty() || l[0] == ';' || l[0] == '#') continue;
        if (l[0] == '[') { size_t e = l.find(']'); d.push_back({ l.substr(1, e == std::string::npos ? std::string::npos : e - 1), {} }); continue; }
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        if (d.empty()) d.push_back({ "", {} });
        d.back().second.push_back({ Trim(l.substr(0, eq)), Trim(l.substr(eq + 1)) });
    }
    fclose(f);
    return d;
}
static const std::string* IniFind(const IniData& d, LPCSTR app, LPCSTR key)
{
    for (auto& s : d)
        if (strcasecmp(s.first.c_str(), app) == 0)
            for (auto& kv : s.second)
                if (strcasecmp(kv.first.c_str(), key) == 0) return &kv.second;
    return nullptr;
}
WINEXTERN UINT GetPrivateProfileIntA(LPCSTR app, LPCSTR key, int def, LPCSTR file)
{
    IniData d = IniLoad(file);
    const std::string* v = IniFind(d, app, key);
    return v ? (UINT)strtol(v->c_str(), NULL, 10) : (UINT)def;
}
WINEXTERN DWORD GetPrivateProfileStringA(LPCSTR app, LPCSTR key, LPCSTR def, LPSTR out, DWORD n, LPCSTR file)
{
    IniData d = IniLoad(file);
    const std::string* v = (app && key) ? IniFind(d, app, key) : nullptr;
    snprintf(out, n, "%s", v ? v->c_str() : (def ? def : ""));
    return (DWORD)strlen(out);
}
WINEXTERN BOOL WritePrivateProfileStringA(LPCSTR app, LPCSTR key, LPCSTR val, LPCSTR file)
{
    IniData d = IniLoad(file);
    auto* sec = (decltype(&d[0]))nullptr;
    for (auto& s : d) if (strcasecmp(s.first.c_str(), app) == 0) sec = &s;
    if (!sec) { d.push_back({ app, {} }); sec = &d.back(); }
    bool set = false;
    for (size_t i = 0; i < sec->second.size(); i++)
        if (key && strcasecmp(sec->second[i].first.c_str(), key) == 0)
        {
            if (val) sec->second[i].second = val; else sec->second.erase(sec->second.begin() + i);
            set = true;
            break;
        }
    if (!set && key && val) sec->second.push_back({ key, val });
    FILE* f = WinFopen(file, "wb");
    if (!f) return FALSE;
    for (auto& s : d)
    {
        fprintf(f, "[%s]\r\n", s.first.c_str());
        for (auto& kv : s.second) fprintf(f, "%s=%s\r\n", kv.first.c_str(), kv.second.c_str());
    }
    fclose(f);
    return TRUE;
}

// ---------------------------------------------------------------- registry (kept in registry.ini)
struct WinRegKey { std::string path; };
static const char* kRegFile = "registry.ini";
WINEXTERN LONG RegOpenKeyExA(HKEY, LPCSTR sub, DWORD, REGSAM, HKEY* out)
{
    *out = (HKEY) new WinRegKey{ sub ? sub : "" };
    return ERROR_SUCCESS;
}
WINEXTERN LONG RegCreateKeyExA(HKEY k, LPCSTR sub, DWORD, LPSTR, DWORD, REGSAM sam, LPSECURITY_ATTRIBUTES, HKEY* out, LPDWORD disp)
{
    if (disp) *disp = 1;
    return RegOpenKeyExA(k, sub, 0, sam, out);
}
WINEXTERN LONG RegQueryValueExA(HKEY k, LPCSTR name, LPDWORD, LPDWORD type, LPBYTE data, LPDWORD size)
{
    WinRegKey* key = (WinRegKey*)k;
    char hex[4096];
    GetPrivateProfileStringA(key->path.c_str(), name, "", hex, sizeof(hex), kRegFile);
    size_t len = strlen(hex);
    if (len < 2) return ERROR_FILE_NOT_FOUND;
    DWORD t = (DWORD)strtoul(std::string(hex, 2).c_str(), NULL, 16);
    DWORD n = (DWORD)((len - 2) / 2);
    if (type) *type = t;
    if (data && size && *size >= n)
        for (DWORD i = 0; i < n; i++) data[i] = (BYTE)strtoul(std::string(hex + 2 + i * 2, 2).c_str(), NULL, 16);
    if (size) *size = n;
    return ERROR_SUCCESS;
}
WINEXTERN LONG RegSetValueExA(HKEY k, LPCSTR name, DWORD, DWORD type, const BYTE* data, DWORD size)
{
    WinRegKey* key = (WinRegKey*)k;
    std::string hex;
    char b[3];
    snprintf(b, sizeof(b), "%02X", (unsigned)(type & 0xFF));
    hex += b;
    for (DWORD i = 0; i < size; i++) { snprintf(b, sizeof(b), "%02X", data[i]); hex += b; }
    WritePrivateProfileStringA(key->path.c_str(), name, hex.c_str(), kRegFile);
    return ERROR_SUCCESS;
}
WINEXTERN LONG RegCloseKey(HKEY k) { delete (WinRegKey*)k; return ERROR_SUCCESS; }

// ---------------------------------------------------------------- time / system
WINEXTERN DWORD GetTickCount(void) { return SDL_GetTicks(); }
WINEXTERN DWORD timeGetTime(void) { return SDL_GetTicks(); }
WINEXTERN UINT timeBeginPeriod(UINT) { return 0; }
WINEXTERN UINT timeEndPeriod(UINT) { return 0; }
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
WINEXTERN void Sleep(DWORD ms) { emscripten_sleep(ms); }
#else
WINEXTERN void Sleep(DWORD ms) { SDL_Delay(ms); }
#endif
WINEXTERN BOOL QueryPerformanceCounter(LARGE_INTEGER* c) { c->QuadPart = (LONGLONG)SDL_GetPerformanceCounter(); return TRUE; }
WINEXTERN BOOL QueryPerformanceFrequency(LARGE_INTEGER* f) { f->QuadPart = (LONGLONG)SDL_GetPerformanceFrequency(); return TRUE; }
static void FillSystemTime(LPSYSTEMTIME st, bool local)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    time_t t = tv.tv_sec;
    struct tm tmv;
    if (local) localtime_r(&t, &tmv); else gmtime_r(&t, &tmv);
    st->wYear = (WORD)(tmv.tm_year + 1900);
    st->wMonth = (WORD)(tmv.tm_mon + 1);
    st->wDayOfWeek = (WORD)tmv.tm_wday;
    st->wDay = (WORD)tmv.tm_mday;
    st->wHour = (WORD)tmv.tm_hour;
    st->wMinute = (WORD)tmv.tm_min;
    st->wSecond = (WORD)tmv.tm_sec;
    st->wMilliseconds = (WORD)(tv.tv_usec / 1000);
}
WINEXTERN void GetLocalTime(LPSYSTEMTIME st) { FillSystemTime(st, true); }
WINEXTERN void GetSystemTime(LPSYSTEMTIME st) { FillSystemTime(st, false); }
WINEXTERN void GlobalMemoryStatus(LPMEMORYSTATUS ms)
{
    memset(ms, 0, sizeof(*ms));
    ms->dwLength = sizeof(*ms);
    ms->dwTotalPhys = (SIZE_T)SDL_GetSystemRAM() * 1024u * 1024u;
    ms->dwAvailPhys = ms->dwTotalPhys / 2;
}
WINEXTERN BOOL GetVersionExA(LPOSVERSIONINFOA v)
{
    v->dwMajorVersion = 5; v->dwMinorVersion = 1; v->dwBuildNumber = 2600; v->dwPlatformId = VER_PLATFORM_WIN32_NT;
    v->szCSDVersion[0] = 0;
    return TRUE;
}
WINEXTERN DWORD GetFileVersionInfoSizeA(LPCSTR, LPDWORD h) { if (h) *h = 0; return 0; }
WINEXTERN BOOL GetFileVersionInfoA(LPCSTR, DWORD, DWORD, LPVOID) { return FALSE; }
WINEXTERN BOOL VerQueryValueA(LPCVOID, LPCSTR, LPVOID*, PUINT) { return FALSE; }
WINEXTERN DWORD GetLastError(void) { return g_lastError; }
WINEXTERN void SetLastError(DWORD e) { g_lastError = e; }
WINEXTERN void OutputDebugStringA(LPCSTR s) { SDL_Log("%s", s ? s : ""); }
WINEXTERN HANDLE GetCurrentThread(void) { return (HANDLE)-2; }
WINEXTERN HANDLE GetCurrentProcess(void) { return (HANDLE)-1; }
WINEXTERN DWORD GetCurrentProcessId(void) { return (DWORD)getpid(); }
WINEXTERN DWORD GetCurrentThreadId(void) { return 1; }
WINEXTERN BOOL IsBadReadPtr(const void* p, UINT_PTR) { return p == NULL; }
WINEXTERN HMODULE LoadLibraryA(LPCSTR) { return NULL; }   // no DLLs (ddraw, dinput, d3d8 probes fail as on a PC without them)
WINEXTERN BOOL FreeLibrary(HMODULE) { return TRUE; }
WINEXTERN FARPROC GetProcAddress(HMODULE, LPCSTR) { return NULL; }
WINEXTERN void ExitProcess(UINT code) { SDL_Quit(); exit((int)code); }
WINEXTERN HANDLE CreateMutexA(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR) { return (HANDLE)&g_lastError; }
WINEXTERN HANDLE CreateEventA(LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCSTR) { return (HANDLE)&g_lastError; }
WINEXTERN HRESULT CoInitialize(LPVOID) { return S_OK; }
WINEXTERN void CoUninitialize(void) {}
WINEXTERN HRESULT CoCreateInstance(REFCLSID, void*, DWORD, REFIID, LPVOID* out) { if (out) *out = NULL; return E_FAIL; }

// ---------------------------------------------------------------- strings
WINEXTERN LPSTR lstrcpynA(LPSTR d, LPCSTR s, int n)
{
    if (n <= 0) return d;
    strncpy(d, s ? s : "", (size_t)n - 1);
    d[n - 1] = 0;
    return d;
}
WINEXTERN char* _itoa(int v, char* buf, int radix)
{
    if (radix == 10) { sprintf(buf, "%d", v); return buf; }
    unsigned u = (unsigned)v;
    char tmp[40];
    int i = 0;
    do { int d = (int)(u % (unsigned)radix); tmp[i++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); u /= (unsigned)radix; } while (u);
    int j = 0;
    while (i) buf[j++] = tmp[--i];
    buf[j] = 0;
    return buf;
}
WINEXTERN char* _strupr(char* s) { for (char* p = s; *p; p++) *p = (char)toupper((unsigned char)*p); return s; }
WINEXTERN char* _strlwr(char* s) { for (char* p = s; *p; p++) *p = (char)tolower((unsigned char)*p); return s; }
WINEXTERN int MultiByteToWideChar(UINT, DWORD, LPCSTR s, int n, LPWSTR w, int wn)
{
    if (n < 0) n = (int)strlen(s) + 1;
    if (!w || wn == 0) return n;
    int m = n < wn ? n : wn;
    for (int i = 0; i < m; i++) w[i] = (unsigned char)s[i];
    return m;
}
WINEXTERN int WideCharToMultiByte(UINT, DWORD, LPCWSTR w, int wn, LPSTR s, int n, LPCSTR, LPBOOL)
{
    if (wn < 0) wn = (int)wcslen(w) + 1;
    if (!s || n == 0) return wn;
    int m = wn < n ? wn : n;
    for (int i = 0; i < m; i++) s[i] = w[i] < 256 ? (char)w[i] : '?';
    return m;
}
