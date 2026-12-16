// Browser file system: the client files stay on the web server (data/ next to the page) and each one is
// downloaded into the in-memory file system the first time the game opens it (emscripten_wget, through
// ASYNCIFY), so the 375 MB of Data are not loaded up front. data/files.txt lists every file: it gives the
// real spelling of a name the game asks for in another case.
#ifdef __EMSCRIPTEN__
#include <windows.h>
#include <emscripten.h>
#include <SDL.h>
#include <sys/stat.h>
#include <string>
#include <unordered_map>

static std::unordered_map<std::string, std::string> g_manifest;   // lower-case path -> real path
static bool g_loaded = false;

static std::string Lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }

static void MkdirParents(const std::string& path)
{
    for (size_t i = 1; i < path.size(); i++)
        if (path[i] == '/') mkdir(path.substr(0, i).c_str(), 0755);
}

static std::string UrlEncode(const std::string& s)
{
    static const char* hex = "0123456789ABCDEF";
    std::string o;
    for (unsigned char c : s)
    {
        if (isalnum(c) || c == '/' || c == '.' || c == '_' || c == '-' || c == '(' || c == ')') o += (char)c;
        else { o += '%'; o += hex[c >> 4]; o += hex[c & 15]; }
    }
    return o;
}

// The file comes from web/mudata.js: kept in IndexedDB after the first visit, prefetched 8 at a time
// for the login screen, retried when a phone drops a request. Returns the size, or -1.
EM_ASYNC_JS(int, mu_fetch, (const char* url, const char* path), {
    var data = await MuData.get(UTF8ToString(url));
    if (!data) return -1;
    FS.writeFile(UTF8ToString(path), data);
    return data.length;
});

static bool Download(const char* url, const char* path)
{
    int n = mu_fetch(url, path);
    if (n < 0) { SDL_Log("MU web: download failed: %s", url); return false; }
    static int files = 0; static double bytes = 0;
    files++; bytes += n;
    EM_ASM({
        var el = document.getElementById('status'); if (!el) return;
        el.textContent = 'Loading files: ' + $0 + ' (' + ($1 / 1048576).toFixed(1) + ' MB)';
        clearTimeout(window.muLoadTimer);
        window.muLoadTimer = setTimeout(function () { el.textContent = ''; }, 2000);
    }, files, bytes);
    return true;
}

WINEXTERN void MuWebFsInit(const char* root)
{
    if (g_loaded) return;
    g_loaded = true;
    mkdir(root, 0755);
    std::string list = std::string(root) + "/.files.txt";
    if (!Download("data/files.txt", list.c_str()))
    {
        SDL_Log("MU web: data/files.txt not found");
        EM_ASM(alert('MU: data/files.txt not found on the web server. Run make_web_data.sh.'));
        return;
    }
    FILE* f = ::fopen(list.c_str(), "rb");
    if (!f) return;
    char line[1024];
    while (fgets(line, sizeof(line), f))
    {
        std::string l = line;
        while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
        if (!l.empty()) g_manifest[Lower(l)] = l;
    }
    fclose(f);
    SDL_Log("MU web: %d files in data/files.txt", (int)g_manifest.size());
}

// rel: path relative to the data root, '/' separators. Returns the host path, downloading the file first
// if it is listed and not yet in memory.
WINEXTERN void MuWebResolve(const char* root, const char* rel, char* out, size_t outSize)
{
    std::string r = rel;
    auto it = g_manifest.find(Lower(r));
    std::string real = it != g_manifest.end() ? it->second : r;
    std::string host = std::string(root) + "/" + real;
    snprintf(out, outSize, "%s", host.c_str());
    MkdirParents(host);
    if (it == g_manifest.end()) return;
    struct stat st;
    if (stat(host.c_str(), &st) == 0) return;
    std::string url = "data/" + UrlEncode(real);
    Download(url.c_str(), host.c_str());
}
#endif
