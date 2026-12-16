// ErrorReport.h - CErrorReport, the MuError.log. Module starting at 0x00404FD0 of the 0.97d binary.
//
// Single object: g_ErrorReport @ 0x055C4C48. vtable 0x0054D4C4 (only the virtual destructor).
// Layout checked from the accesses of the module's functions (0x110 bytes):
//
//   +0x000  vptr
//   +0x004  m_hFile
//   +0x008  m_lpszFileName[MAX_PATH]
//   +0x10C  m_iKey             current position in the 16-byte XOR key
//
// Names and structure: ErrorReport.h from 5.2. 0.97d has no HexWrite.
#pragma once

#define MAX_LENGTH_CPUNAME  ( 128)
#define MAX_LENGTH_OSINFO   ( 128)
#define MAX_DXVERSION       ( 128)

// Offsets checked in WriteSystemInfo @ 0x004054C0.
typedef struct
{
    char m_lpszCPU[MAX_LENGTH_CPUNAME];     // +0x000
    char m_lpszOS[MAX_LENGTH_OSINFO];       // +0x080
    int m_iMemorySize;                      // +0x100
    char m_lpszDxVersion[MAX_DXVERSION];    // +0x104
} ER_SystemInfo;

C_ASSERT(FIELD_OFFSET(ER_SystemInfo, m_iMemorySize) == 0x100);
C_ASSERT(FIELD_OFFSET(ER_SystemInfo, m_lpszDxVersion) == 0x104);

class CErrorReport
{
public:
    CErrorReport();
    virtual ~CErrorReport();
    void Clear(void);

protected:
    HANDLE m_hFile;
    char m_lpszFileName[MAX_PATH];
    int m_iKey;

public:
    void Create(char* lpszFileName);
    void Destroy(void);
protected:
    void CutHead(void);
    char* CheckHeadToCut(char* lpszBuffer, DWORD dwNumber);

protected:
    BOOL WriteFile(HANDLE hFile, void* lpBuffer, DWORD nNumberOfBytesToWrite, LPDWORD lpNumberOfBytesWritten, LPOVERLAPPED lpOverlapped);
public:
    void WriteDebugInfoStr(char* lpszToWrite);
    void Write(const char* lpszFormat, ...);

    void AddSeparator(void);
    void WriteLogBegin(void);
    void WriteCurrentTime(BOOL bLineShift = TRUE);
    void WriteSystemInfo(ER_SystemInfo* si);
    void WriteOpenGLInfo(void);
    void WriteImeInfo(HWND hWnd);
    void WriteSoundCardInfo(void);
};

C_ASSERT(sizeof(CErrorReport) == 0x110);

extern CErrorReport g_ErrorReport;      // 0x055C4C48

// @ 0x00406490 - fills the ER_SystemInfo (processor, memory, Windows, DirectX).
void GetSystemInfo(ER_SystemInfo* si);

C_ASSERT(sizeof(ER_SystemInfo) == 0x184);

// @ 0x00406990 - installs the terminate handler and the Windows exception translator.
void AttachExceptionHandler(void);
