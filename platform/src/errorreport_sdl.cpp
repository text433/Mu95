// Replacement of Utilities/Log/ErrorReport.cpp: the same log (MuError.log) without the Windows
// crash handler, DirectX and sound-card probes. Lines also go to logcat / stderr.
#include "stdafx.h"
#include <SDL.h>
#include "Utilities/Log/ErrorReport.h"

CErrorReport::CErrorReport() { Clear(); }
CErrorReport::~CErrorReport() { Destroy(); }
void CErrorReport::Clear(void) { m_hFile = INVALID_HANDLE_VALUE; m_lpszFileName[0] = 0; m_iKey = 0; }

void CErrorReport::Create(char* lpszFileName)
{
    Destroy();
    strncpy(m_lpszFileName, lpszFileName, MAX_PATH - 1);
    m_lpszFileName[MAX_PATH - 1] = 0;
    m_hFile = CreateFileA(m_lpszFileName, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (m_hFile != INVALID_HANDLE_VALUE) SetFilePointer(m_hFile, 0, NULL, FILE_END);
}
void CErrorReport::Destroy(void)
{
    if (m_hFile != INVALID_HANDLE_VALUE) CloseHandle(m_hFile);
    m_hFile = INVALID_HANDLE_VALUE;
}
void CErrorReport::CutHead(void) {}
char* CErrorReport::CheckHeadToCut(char* lpszBuffer, DWORD) { return lpszBuffer; }
BOOL CErrorReport::WriteFile(HANDLE hFile, void* lpBuffer, DWORD n, LPDWORD written, LPOVERLAPPED ov)
{
    return ::WriteFile(hFile, lpBuffer, n, written, ov);
}
void CErrorReport::WriteDebugInfoStr(char* s)
{
    SDL_Log("%s", s);
    if (m_hFile == INVALID_HANDLE_VALUE) return;
    DWORD w;
    WriteFile(m_hFile, s, (DWORD)strlen(s), &w, NULL);
    FlushFileBuffers(m_hFile);
}
void CErrorReport::Write(const char* fmt, ...)
{
    char buf[4096];
    va_list va;
    va_start(va, fmt);
    vsnprintf(buf, sizeof(buf), fmt, va);
    va_end(va);
    WriteDebugInfoStr(buf);
}
void CErrorReport::AddSeparator(void) { Write("-------------------------------------------------------------------------------------\r\n"); }
void CErrorReport::WriteLogBegin(void) { Write("###### Log Begin ######\r\n"); }
void CErrorReport::WriteCurrentTime(BOOL bLineShift)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    Write("%04d/%02d/%02d %02d:%02d%s", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, bLineShift ? "\r\n" : "");
}
void CErrorReport::WriteSystemInfo(ER_SystemInfo*) { Write("<System information>\r\nPlatform: %s, %d MB RAM\r\n", SDL_GetPlatform(), SDL_GetSystemRAM()); }
void CErrorReport::WriteOpenGLInfo(void)
{
    Write("<OpenGL information>\r\nVendor\t\t: %s\r\nRender\t\t: %s\r\nOpenGL version\t: %s\r\n",
          (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER), (const char*)glGetString(GL_VERSION));
}
void CErrorReport::WriteImeInfo(HWND) {}
void CErrorReport::WriteSoundCardInfo(void) {}
void GetSystemInfo(ER_SystemInfo* si) { memset(si, 0, sizeof(*si)); }
void AttachExceptionHandler(void) {}
