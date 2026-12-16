// The part of GDI the client uses to rasterize text: a memory DC with a 24-bit DIB selected, a font,
// TextOut and GetTextExtentPoint. Glyphs come from a TrueType font through stb_truetype.
#include <windows.h>
#include <SDL.h>
#include <string>
#include <vector>
#include "mu_platform.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#undef fopen

struct WinBitmap { int w, h, stride; BYTE* bits; bool ownBits; };
struct WinFont { int height; int weight; float scale; int ascent; };
struct WinDC { WinBitmap* bmp; WinFont* font; COLORREF text; COLORREF bk; int bkMode; bool window; };

static std::vector<unsigned char> g_fontData;
static stbtt_fontinfo g_font;
static bool g_fontOk = false;
// HGDIOBJ is untyped: objects are told apart by these tables.
static std::vector<void*> g_fonts, g_bitmaps;

static bool LoadFontFile(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    g_fontData.resize((size_t)n);
    fread(g_fontData.data(), 1, (size_t)n, f);
    fclose(f);
    if (!stbtt_InitFont(&g_font, g_fontData.data(), stbtt_GetFontOffsetForIndex(g_fontData.data(), 0)))
        return false;
    SDL_Log("MU font: %s", path);
    return true;
}

static void EnsureFont(void)
{
    if (g_fontOk) return;
    char host[1024];
    // 1) font.ttf next to the Data folder (the user may put any TTF there), 2) system fonts.
    WinPathToHost("font.ttf", host, sizeof(host));
    const char* candidates[] = {
        host,
        "/system/fonts/DroidSans.ttf",
        "/system/fonts/Roboto-Regular.ttf",
        "/system/fonts/NotoSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    };
    for (const char* c : candidates)
        if (LoadFontFile(c)) { g_fontOk = true; return; }
    SDL_Log("MU font: no TrueType font found, text will be empty");
}

WINEXTERN HFONT CreateFontA(int h, int, int, int, int weight, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR)
{
    EnsureFont();
    WinFont* f = new WinFont;
    // Win32: a positive height is the cell height (ascent + descent), a negative one the em height.
    f->height = h < 0 ? -h : (h == 0 ? 12 : h);
    f->weight = weight;
    f->scale = g_fontOk ? (h < 0 ? stbtt_ScaleForMappingEmToPixels(&g_font, (float)f->height) : stbtt_ScaleForPixelHeight(&g_font, (float)f->height)) : 1.0f;
    int asc = 0, desc = 0, gap = 0;
    if (g_fontOk) stbtt_GetFontVMetrics(&g_font, &asc, &desc, &gap);
    f->ascent = (int)(asc * f->scale + 0.5f);
    g_fonts.push_back(f);
    return f;
}

WINEXTERN HDC CreateCompatibleDC(HDC)
{
    WinDC* dc = new WinDC;
    dc->bmp = NULL; dc->font = NULL; dc->text = 0; dc->bk = 0xFFFFFF; dc->bkMode = OPAQUE; dc->window = false;
    return dc;
}

WINEXTERN HDC GetDC(HWND)
{
    static WinDC windowDC = { NULL, NULL, 0, 0xFFFFFF, OPAQUE, true };
    return &windowDC;
}
WINEXTERN int ReleaseDC(HWND, HDC) { return 1; }

WINEXTERN HBITMAP CreateDIBSection(HDC, const BITMAPINFO* bmi, UINT, void** bits, HANDLE, DWORD)
{
    WinBitmap* b = new WinBitmap;
    b->w = bmi->bmiHeader.biWidth;
    b->h = bmi->bmiHeader.biHeight < 0 ? -bmi->bmiHeader.biHeight : bmi->bmiHeader.biHeight;
    int bpp = bmi->bmiHeader.biBitCount ? bmi->bmiHeader.biBitCount : 24;
    b->stride = ((b->w * bpp + 31) / 32) * 4;
    b->bits = (BYTE*)calloc((size_t)b->stride * b->h, 1);
    b->ownBits = true;
    if (bits) *bits = b->bits;
    g_bitmaps.push_back(b);
    return b;
}

static bool IsIn(std::vector<void*>& v, void* p) { for (void* q : v) if (q == p) return true; return false; }

WINEXTERN HGDIOBJ SelectObject(HDC hdc, HGDIOBJ obj)
{
    WinDC* dc = (WinDC*)hdc;
    if (!dc || !obj) return NULL;
    if (IsIn(g_bitmaps, obj))
    {
        HGDIOBJ old = dc->bmp;
        dc->bmp = (WinBitmap*)obj;
        return old;
    }
    if (IsIn(g_fonts, obj))
    {
        HGDIOBJ old = dc->font;
        dc->font = (WinFont*)obj;
        return old;
    }
    return NULL;
}

WINEXTERN BOOL DeleteObject(HGDIOBJ obj)
{
    for (size_t i = 0; i < g_fonts.size(); i++)
        if (g_fonts[i] == obj) { delete (WinFont*)obj; g_fonts.erase(g_fonts.begin() + i); return TRUE; }
    for (size_t i = 0; i < g_bitmaps.size(); i++)
        if (g_bitmaps[i] == obj) { WinBitmap* b = (WinBitmap*)obj; if (b->ownBits) free(b->bits); delete b; g_bitmaps.erase(g_bitmaps.begin() + i); return TRUE; }
    return TRUE;
}
WINEXTERN BOOL DeleteDC(HDC hdc) { WinDC* dc = (WinDC*)hdc; if (dc && !dc->window) delete dc; return TRUE; }
WINEXTERN COLORREF SetTextColor(HDC hdc, COLORREF c) { WinDC* dc = (WinDC*)hdc; if (!dc) return 0; COLORREF o = dc->text; dc->text = c; return o; }
WINEXTERN COLORREF SetBkColor(HDC hdc, COLORREF c) { WinDC* dc = (WinDC*)hdc; if (!dc) return 0; COLORREF o = dc->bk; dc->bk = c; return o; }
WINEXTERN int SetBkMode(HDC hdc, int m) { WinDC* dc = (WinDC*)hdc; if (!dc) return 0; int o = dc->bkMode; dc->bkMode = m; return o; }
WINEXTERN HGDIOBJ GetStockObject(int) { return NULL; }
WINEXTERN BOOL SetRect(LPRECT r, int l, int t, int ri, int b) { r->left = l; r->top = t; r->right = ri; r->bottom = b; return TRUE; }

// Single-byte text (Windows-1252 / Latin-1): each byte is its own code point.
static int CharAdvance(WinFont* f, unsigned char c, unsigned char next)
{
    int adv, lsb;
    stbtt_GetCodepointHMetrics(&g_font, c, &adv, &lsb);
    int kern = next ? stbtt_GetCodepointKernAdvance(&g_font, c, next) : 0;
    int px = (int)((adv + kern) * f->scale + 0.5f);
    if (f->weight >= FW_BOLD) px += 1;
    return px;
}

WINEXTERN BOOL GetTextExtentPoint32A(HDC hdc, LPCSTR s, int len, LPSIZE sz)
{
    WinDC* dc = (WinDC*)hdc;
    sz->cx = 0;
    sz->cy = dc && dc->font ? dc->font->height : 12;
    if (!dc || !dc->font || !g_fontOk || !s) return TRUE;
    const unsigned char* p = (const unsigned char*)s;
    for (int i = 0; i < len; i++) sz->cx += CharAdvance(dc->font, p[i], i + 1 < len ? p[i + 1] : 0);
    return TRUE;
}

WINEXTERN BOOL TextOutA(HDC hdc, int x, int y, LPCSTR s, int len)
{
    WinDC* dc = (WinDC*)hdc;
    if (!dc || !dc->bmp || !dc->font || !g_fontOk || !s) return FALSE;
    WinBitmap* b = dc->bmp;
    WinFont* f = dc->font;
    BYTE r = GetRValue(dc->text), g = GetGValue(dc->text), bl = GetBValue(dc->text);
    const unsigned char* p = (const unsigned char*)s;
    int penX = x;
    int baseline = y + f->ascent;
    for (int i = 0; i < len; i++)
    {
        unsigned char c = p[i];
        int w, h, xo, yo;
        unsigned char* glyph = stbtt_GetCodepointBitmap(&g_font, f->scale, f->scale, c, &w, &h, &xo, &yo);
        for (int pass = 0; pass < (f->weight >= FW_BOLD ? 2 : 1); pass++)
            for (int gy = 0; gy < h; gy++)
            {
                int py = baseline + yo + gy;
                if (py < 0 || py >= b->h) continue;
                BYTE* row = b->bits + (size_t)py * b->stride;
                for (int gx = 0; gx < w; gx++)
                {
                    int px = penX + xo + gx + pass;
                    if (px < 0 || px >= b->w) continue;
                    // NONANTIALIASED_QUALITY: on/off pixels, as the client tests only "non zero".
                    if (glyph[gy * w + gx] >= 112)
                    {
                        BYTE* d = row + px * 3;
                        d[0] = bl; d[1] = g; d[2] = r;
                    }
                }
            }
        stbtt_FreeBitmap(glyph, NULL);
        penX += CharAdvance(f, c, i + 1 < len ? p[i + 1] : 0);
    }
    return TRUE;
}

