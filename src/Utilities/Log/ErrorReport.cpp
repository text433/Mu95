// ErrorReport.cpp - CErrorReport, the MuError.log. Module starting at 0x00404FD0 of the 0.97d binary.
//
// Ported in this file:
//   0x00404FD0  Xor_ConvertBlock
//   0x00405060  Xor_ConvertBuffer
//   0x004050E0  CErrorReport::CErrorReport
//   0x00405100  "scalar deleting destructor" (compiler-generated)
//   0x00405120  CErrorReport::~CErrorReport
//   0x00405130  CErrorReport::Clear
//   0x00405150  CErrorReport::Create
//   0x004051C0  CErrorReport::Destroy
//   0x004051E0  CErrorReport::CutHead
//   0x004052C0  CErrorReport::CheckHeadToCut
//   0x00405350  CErrorReport::WriteFile
//   0x004053A0  CErrorReport::WriteDebugInfoStr
//   0x004053E0  CErrorReport::Write
//   0x00405420  CErrorReport::AddSeparator
//   0x00405430  CErrorReport::WriteLogBegin
//   0x00405440  CErrorReport::WriteCurrentTime
//   0x004054C0  CErrorReport::WriteSystemInfo
//   0x00405550  CErrorReport::WriteOpenGLInfo
//   0x00405600  CErrorReport::WriteImeInfo
//   0x004056B0  DSoundEnumCallback
//   0x00405750  CErrorReport::WriteSoundCardInfo
//
//   0x004058C0  GetOSVersion
//   0x00405CC0  GetCPUFrequency
//   0x00405DE0  GetCPUInfo
//   0x00406110  GetDXVersion
//   0x00406490  GetSystemInfo
//   0x00406500  WriteRegisterAndCallStack
//   0x00406600  TerminateHandler
//   0x00406650  SeTranslator
//   0x00406990  AttachExceptionHandler
//
// Names: ErrorReport.cpp of 5.2. Body: 0.97d binary. Differences from 5.2:
//   - the log is written ENCRYPTED: WriteFile and CutHead pass the content through the 16-byte XOR
//     (in 5.2 those two calls are commented out and the log comes out in plain text);
//   - the file is "MuError.log" in the current folder;
//   - Write formats with wvsprintf (no %f) and does not zero the buffer;
//   - WriteDebugInfoStr does not recreate the file when the write fails;
//   - WriteOpenGLInfo/WriteImeInfo texts with extra spaces before the tabs;
//   - GetDXVersion's debug messages go out through OutputDebugString, without the "===> ".
//
// The g_ErrorReport object (0x055C4C48) is defined in globals.cpp: in the binary its static
// initialization (0x00411F80) and the destructor's atexit (0x00411FA0) live in another module.

#include "stdafx.h"
#include <eh.h>
#include <objbase.h>
#include <imm.h>
#include <mmreg.h>
#include <dsound.h>
#include <ddraw.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <dmusicc.h>
#include "Utilities/Log/ErrorReport.h"
#include "Winmain.h"


#define XOR_KEY_SIZE    (16)

// @ 0x00404FD0 - XOR of iSize bytes with the key, starting at key position iKey.
static void Xor_ConvertBlock(BYTE* lpBuffer, int iSize, int iKey)
{
    BYTE byXorKey[XOR_KEY_SIZE] = { 0x7C, 0xBD, 0x81, 0x9F, 0x3D, 0x93, 0xE2, 0x56,
                                    0x2A, 0x73, 0xD2, 0x3E, 0xF2, 0x83, 0x95, 0xBF };
    for (int i = 0; i < iSize; ++i)
    {
        lpBuffer[i] ^= byXorKey[i + iKey];
    }
}

// @ 0x00405060 - encrypts/decrypts the buffer in place, continuing from key position iKey;
// returns the position where the key stopped. On the early return the position may come out as 16
// (without the modulus); the next call treats 16 as 0, so it comes to the same thing.
static int Xor_ConvertBuffer(void* lpBuffer, int iSize, int iKey = 0)
{
    int iSizeLeft = iSize;
    BYTE* lpCurrent = (BYTE*)lpBuffer;

    int iConvertSize = min((XOR_KEY_SIZE - iKey) % XOR_KEY_SIZE, iSize);
    Xor_ConvertBlock(lpCurrent, iConvertSize, iKey);
    lpCurrent += iConvertSize;
    iSizeLeft -= iConvertSize;
    if (iSizeLeft <= 0)
    {
        return (iConvertSize + iKey);
    }

    while (iSizeLeft >= XOR_KEY_SIZE)
    {
        iConvertSize = XOR_KEY_SIZE;
        Xor_ConvertBlock(lpCurrent, iConvertSize, 0);
        lpCurrent += iConvertSize;
        iSizeLeft -= iConvertSize;
    }

    iConvertSize = iSizeLeft;
    Xor_ConvertBlock(lpCurrent, iConvertSize, 0);

    return (iConvertSize);
}

// @ 0x004050E0
CErrorReport::CErrorReport()
{
    Clear();
    Create("MuError.log");
}

// @ 0x00405120
CErrorReport::~CErrorReport()
{
    Destroy();
}

// @ 0x00405130
void CErrorReport::Clear(void)
{
    m_hFile = INVALID_HANDLE_VALUE;
    m_lpszFileName[0] = '\0';
    m_iKey = 0;
}

// @ 0x00405150 - opens (or creates) the log, trims the beginning and positions at the end.
void CErrorReport::Create(char* lpszFileName)
{
    strcpy(m_lpszFileName, lpszFileName);
    m_iKey = 0;
    m_hFile = CreateFile(m_lpszFileName, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    CutHead();
    SetFilePointer(m_hFile, 0, NULL, FILE_END);
}

// @ 0x004051C0
void CErrorReport::Destroy(void)
{
    CloseHandle(m_hFile);
    Clear();
}

// @ 0x004051E0 - reads the whole log (up to 128 KB), decrypts and, if there are 5 or more sessions or
// 32 KB or more, rewrites only the end.
void CErrorReport::CutHead(void)
{
    DWORD dwNumber;
    char lpszBuffer[128 * 1024];
    ReadFile(m_hFile, lpszBuffer, 128 * 1024 - 1, &dwNumber, NULL);
    m_iKey = Xor_ConvertBuffer(lpszBuffer, dwNumber);
    lpszBuffer[dwNumber] = '\0';
    char* lpCut = CheckHeadToCut(lpszBuffer, dwNumber);
    if (dwNumber >= 32 * 1024 - 1)
    {
        lpCut = &lpszBuffer[32 * 1024 - 1];
    }
    if (lpCut != lpszBuffer)
    {
        CloseHandle(m_hFile);
        DeleteFile(m_lpszFileName);
        m_hFile = CreateFile(m_lpszFileName, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        DWORD dwSize = dwNumber - (lpCut - lpszBuffer);
        m_iKey = 0;
        WriteFile(m_hFile, lpCut, dwSize, &dwNumber, NULL);
    }
}

// @ 0x004052C0 - searches for the session start markers; with 5 or more, returns the
// fourth from the end (the one that stays). Otherwise returns the buffer itself.
char* CErrorReport::CheckHeadToCut(char* lpszBuffer, DWORD dwNumber)
{
    char* lpszBegin = "###### Log Begin ######";
    int iLengthOfBegin = strlen(lpszBegin);
    char* lpFoundList[128];
    int iFoundCount = 0;

    for (char* lpFind = lpszBuffer; lpFind && *lpFind; )
    {
        lpFind = strchr(lpFind, (int)'#');
        if (lpFind)
        {
            if (0 == strncmp(lpFind, lpszBegin, iLengthOfBegin))
            {
                lpFoundList[iFoundCount++] = lpFind;
                lpFind += iLengthOfBegin;
            }
            else
            {
                lpFind++;
            }
        }
    }

    if (iFoundCount >= 5)
    {
        return (lpFoundList[iFoundCount - 4]);
    }

    return (lpszBuffer);
}

// @ 0x00405350 - encrypts the buffer IN PLACE (the caller's text stays encrypted) and writes.
BOOL CErrorReport::WriteFile(HANDLE hFile, void* lpBuffer, DWORD nNumberOfBytesToWrite, LPDWORD lpNumberOfBytesWritten, LPOVERLAPPED lpOverlapped)
{
    m_iKey = Xor_ConvertBuffer(lpBuffer, nNumberOfBytesToWrite, m_iKey);
    return (::WriteFile(hFile, lpBuffer, nNumberOfBytesToWrite, lpNumberOfBytesWritten, lpOverlapped));
}

// @ 0x004053A0
void CErrorReport::WriteDebugInfoStr(char* lpszToWrite)
{
    if (m_hFile != INVALID_HANDLE_VALUE)
    {
        DWORD dwNumber;
        WriteFile(m_hFile, lpszToWrite, strlen(lpszToWrite), &dwNumber, NULL);
    }
}

// @ 0x004053E0 - formats with wvsprintf (limit of 1024 characters, no %f) and writes.
void CErrorReport::Write(const char* lpszFormat, ...)
{
    char lpszBuffer[1024];
    va_list va;
    va_start(va, lpszFormat);
    wvsprintf(lpszBuffer, lpszFormat, va);
    va_end(va);

    WriteDebugInfoStr(lpszBuffer);
}

// @ 0x00405420
void CErrorReport::AddSeparator(void)
{
    Write("-------------------------------------------------------------------------------------\r\n");
}

// @ 0x00405430
void CErrorReport::WriteLogBegin(void)
{
    Write("###### Log Begin ######\r\n");
}

// @ 0x00405440 - uses g_ErrorReport, not this (same as 5.2).
void CErrorReport::WriteCurrentTime(BOOL bLineShift)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    g_ErrorReport.Write("%4d/%02d/%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    if (bLineShift)
    {
        g_ErrorReport.Write("\r\n");
    }
}

// @ 0x004054C0
void CErrorReport::WriteSystemInfo(ER_SystemInfo* si)
{
    Write("<System information>\r\n");
    Write("OS \t\t\t: %s\r\n", si->m_lpszOS);
    Write("CPU \t\t\t: %s\r\n", si->m_lpszCPU);
    Write("RAM \t\t\t: %dMB\r\n", 1 + (si->m_iMemorySize / 1024 / 1024));
    AddSeparator();
    Write("Direct-X \t\t: %s\r\n", si->m_lpszDxVersion);
}

// @ 0x00405550
void CErrorReport::WriteOpenGLInfo(void)
{
    Write("<OpenGL information>\r\n");
    Write("Vendor \t\t\t: %s\r\n", (char*)glGetString(GL_VENDOR));
    Write("Render \t\t\t: %s\r\n", (char*)glGetString(GL_RENDERER));
    Write("OpenGL version \t\t: %s\r\n", (char*)glGetString(GL_VERSION));
    GLint iResult[2];
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, iResult);
    Write("Max Texture size \t: %d x %d\r\n", iResult[0], iResult[0]);
    glGetIntegerv(GL_MAX_VIEWPORT_DIMS, iResult);
    Write("Max Viewport size \t: %d x %d\r\n", iResult[0], iResult[1]);
}

// @ 0x00405600
void CErrorReport::WriteImeInfo(HWND hWnd)
{
    char lpszTemp[256];

    Write("<IME information>\r\n");

    HIMC hImc = ImmGetContext(hWnd);
    if (hImc)
    {
        HKL hKl = GetKeyboardLayout(0);
        ImmGetDescription(hKl, lpszTemp, 256);
        Write("IME Name \t\t: %s\r\n", lpszTemp);
        ImmGetIMEFileName(hKl, lpszTemp, 256);
        Write("IME File Name \t\t: %s\r\n", lpszTemp);
        ImmReleaseContext(hWnd, hImc);
    }
    GetKeyboardLayoutName(lpszTemp);
    Write("Keyboard type\t\t: %s\r\n", lpszTemp);
}

// 0x140 bytes per card; the whole list is 0x1904 (20 cards + the counter at +0x1900).
typedef struct tagER_SOUNDDEVICE
{
    char    szGuid[64];
    char    szDeviceName[128];
    char    szDriverName[128];
} ER_SOUNDDEVICEINFO;

typedef struct tagSOUNDDEVICEENUM
{
    enum { MAX_DEVICENUM = 20 };

    tagSOUNDDEVICEENUM() { nDeivceCount = 0; }

    ER_SOUNDDEVICEINFO      infoSoundDevice[MAX_DEVICENUM];
    size_t                  nDeivceCount;

    tagER_SOUNDDEVICE& operator [] (size_t p)
    {
        return infoSoundDevice[p];
    }
    tagER_SOUNDDEVICE& GetNextDevice()
    {
        return infoSoundDevice[nDeivceCount];
    }
} ER_SOUNDDEVICEENUMINFO;

C_ASSERT(sizeof(ER_SOUNDDEVICEINFO) == 0x140);
C_ASSERT(FIELD_OFFSET(ER_SOUNDDEVICEENUMINFO, nDeivceCount) == 0x1900);

// @ 0x004056B0 - records name and driver of each enumerated sound card. Does not check the limit
// of 20 cards.
INT_PTR CALLBACK DSoundEnumCallback(GUID* pGUID, LPSTR strDesc, LPSTR strDrvName, VOID* pContext)
{
    if (pGUID)
    {
        ER_SOUNDDEVICEENUMINFO* pSoundDeviceEnumInfo = (ER_SOUNDDEVICEENUMINFO*)pContext;
        strcpy(pSoundDeviceEnumInfo->GetNextDevice().szDeviceName, strDesc);
        strcpy(pSoundDeviceEnumInfo->GetNextDevice().szDriverName, strDrvName);
        pSoundDeviceEnumInfo->nDeivceCount++;
    }

    return TRUE;
}

// @ 0x00405750
void CErrorReport::WriteSoundCardInfo(void)
{
    ER_SOUNDDEVICEENUMINFO sdi;
    DirectSoundEnumerate((LPDSENUMCALLBACK)DSoundEnumCallback, &sdi);

    if (sdi.nDeivceCount > 0)
    {
        Write("<Sound card information>\r\n");
    }
    else
    {
        Write("No sound card found.\r\n");
        return;
    }

    for (unsigned int i = 0; i < sdi.nDeivceCount; ++i)
    {
        Write("Sound Card \t\t: %s\r\n", sdi.infoSoundDevice[i].szDeviceName);

        char lpszBuffer[MAX_PATH];
        GetSystemDirectory(lpszBuffer, MAX_PATH);
        strcat(lpszBuffer, "\\drivers\\");
        strcat(lpszBuffer, sdi.infoSoundDevice[i].szDriverName);

        WORD wVersion[4];
        GetFileVersion(lpszBuffer, wVersion);
        Write("Sound Card Driver\t: %s (%d.%d.%d.%d)\r\n", sdi.infoSoundDevice[i].szDriverName, wVersion[0], wVersion[1], wVersion[2], wVersion[3]);
    }
    AddSeparator();
}

// ---------------------------------------------------------------------------------------------
// System information collection for the log header.
// ---------------------------------------------------------------------------------------------

// @ 0x004058C0 - name and build of Windows into si->m_lpszOS.
//
// GetVersionEx is deprecated in the current SDK, but it is what the binary calls (and, without a manifest,
// it returns at most 6.2 on new Windows - the original gets the same). The C4996 warning is
// turned off only here.
//
// ORIGINAL BEHAVIOR, preserved (same as 5.2): dwBufLen goes to RegQueryValueEx without
// being initialized.
#pragma warning(push)
#pragma warning(disable: 4996)
void GetOSVersion(ER_SystemInfo* si)
{
    char* lpszUnknown = "Unknown";
    char lpszTemp[256];

    OSVERSIONINFO osiOne;
    osiOne.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
    GetVersionEx(&osiOne);
    int iBuildNumberType = 0;

    wsprintf(si->m_lpszOS, "%s %d.%d ", lpszUnknown, osiOne.dwMajorVersion, osiOne.dwMinorVersion);
    switch (osiOne.dwMajorVersion)
    {
    case 3:
        switch (osiOne.dwMinorVersion)
        {
        case 51:
            strcpy(si->m_lpszOS, "Windows NT 3.51");
            break;
        }
        break;
    case 4:
        switch (osiOne.dwMinorVersion)
        {
        case 0:
            switch (osiOne.dwPlatformId)
            {
            case VER_PLATFORM_WIN32_WINDOWS:
                strcpy(si->m_lpszOS, "Windows 95 ");
                if (osiOne.szCSDVersion[1] == 'C' || osiOne.szCSDVersion[1] == 'B')
                {
                    strcat(si->m_lpszOS, "OSR2");
                }
                iBuildNumberType = 1;
                break;
            case VER_PLATFORM_WIN32_NT:
                strcpy(si->m_lpszOS, "Windows NT 4.0 ");
                break;
            }
            break;
        case 10:
            strcpy(si->m_lpszOS, "Windows 98 ");
            if (osiOne.szCSDVersion[1] == 'A')
            {
                strcat(si->m_lpszOS, "SE ");
            }
            iBuildNumberType = 1;
            break;
        case 90:
            strcpy(si->m_lpszOS, "Windows Me ");
            iBuildNumberType = 1;
            break;
        }
        break;
    case 5:
        switch (osiOne.dwMinorVersion)
        {
        case 0:
            strcpy(si->m_lpszOS, "Windows 2000 ");
            {
                HKEY hKey;
                DWORD dwBufLen;
                if (ERROR_SUCCESS == RegOpenKeyEx(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\ProductOptions",
                    0, KEY_QUERY_VALUE, &hKey))
                {
                    if (ERROR_SUCCESS == RegQueryValueEx(hKey, "ProductType", NULL, NULL, (LPBYTE)lpszTemp, &dwBufLen))
                    {
                        if (0 == lstrcmpi("WINNT", lpszTemp))
                        {
                            strcat(si->m_lpszOS, "Professional ");
                        }
                        if (0 == lstrcmpi("LANMANNT", lpszTemp))
                        {
                            strcat(si->m_lpszOS, "Server ");
                        }
                        if (0 == lstrcmpi("SERVERNT", lpszTemp))
                        {
                            strcat(si->m_lpszOS, "Advanced Server ");
                        }
                    }
                    RegCloseKey(hKey);
                }
            }
            break;
        case 1:
            strcpy(si->m_lpszOS, "Windows XP ");
            break;
        case 2:
            strcpy(si->m_lpszOS, "Windows 2003 family ");
            break;
        }
        break;
    }

    switch (iBuildNumberType)
    {
    case 0:
        wsprintf(lpszTemp, "Build %d ", osiOne.dwBuildNumber);
        break;
    case 1:
        wsprintf(lpszTemp, "Build %d.%d.%d ", HIBYTE(HIWORD(osiOne.dwBuildNumber)), LOBYTE(HIWORD(osiOne.dwBuildNumber)), LOWORD(osiOne.dwBuildNumber));
        break;
    }
    strcat(si->m_lpszOS, lpszTemp);

    wsprintf(lpszTemp, "(%s)", osiOne.szCSDVersion);
    strcat(si->m_lpszOS, lpszTemp);
}
#pragma warning(pop)

// @ 0x00405CC0 - measures the processor clock: counts RDTSC during uiMeasureMSecs of Sleep,
// at real-time priority and pinned to the first processor. Returns 0 if there is no TSC
// or high-resolution counter.
__int64 GetCPUFrequency(unsigned int uiMeasureMSecs)
{
    DWORD reg;
    __asm
    {
        mov eax, 1
        cpuid
        mov reg, edx
    }

    // bit 4 of EDX: TSC available
    if (!(reg & (1 << 4)))
    {
        return (0);
    }

    __int64 llFreq;
    if (!QueryPerformanceFrequency((LARGE_INTEGER*)&llFreq))
    {
        return (0);
    }

    HANDLE hProcess = GetCurrentProcess();
    HANDLE hThread = GetCurrentThread();
    DWORD dwCurPriorityClass = GetPriorityClass(hProcess);
    int iCurThreadPriority = GetThreadPriority(hThread);
    DWORD dwProcessMask, dwSystemMask, dwNewMask = 1;
    GetProcessAffinityMask(hProcess, &dwProcessMask, &dwSystemMask);

    SetPriorityClass(hProcess, REALTIME_PRIORITY_CLASS);
    SetThreadPriority(hThread, THREAD_PRIORITY_TIME_CRITICAL);
    SetProcessAffinityMask(hProcess, dwNewMask);

    // Loose CPUID, only to serialize (EAX is whatever is left from the previous call).
    __asm { cpuid }

    __int64 llStartTime, llEndTime;
    __int64 llStart, llEnd;

    QueryPerformanceCounter((LARGE_INTEGER*)&llStartTime);

    __asm
    {
        rdtsc
        mov dword ptr[llStart + 4], edx
        mov dword ptr[llStart], eax
    }

    Sleep(uiMeasureMSecs);

    QueryPerformanceCounter((LARGE_INTEGER*)&llEndTime);

    __asm
    {
        rdtsc
        mov dword ptr[llEnd + 4], edx
        mov dword ptr[llEnd], eax
    }

    SetProcessAffinityMask(hProcess, dwProcessMask);
    SetThreadPriority(hThread, iCurThreadPriority);
    SetPriorityClass(hProcess, dwCurPriorityClass);

    __int64 llDif = llEnd - llStart;
    __int64 llTimeDif = llEndTime - llStartTime;

    __int64 llFrequency = (__int64)(((double)llDif) / (((double)llTimeDif) / llFreq));

    return llFrequency;
}

// @ 0x00405DE0 - vendor (CPUID 0), model by family/model (CPUID 1) and clock in MHz
// into si->m_lpszCPU.
//
// ORIGINAL BEHAVIOR, preserved (same as 5.2): in the AMD branch `case 4` has no break
// and falls into `case 5`, so an AMD 486/586 gets two names; and the 12 bytes of the vendor
// are written without a terminator (what guarantees the zero is the ZeroMemory of GetSystemInfo).
void GetCPUInfo(ER_SystemInfo* si)
{
    char* lpszUnknown = "Unknown";
    char lpszTemp[256];

    DWORD eaxreg, ebxreg, ecxreg, edxreg;

    __asm
    {
        mov eax, 0
        cpuid
        mov eaxreg, eax
        mov ebxreg, ebx
        mov edxreg, edx
        mov ecxreg, ecx
    }

    int iBrand = ebxreg;
    *((DWORD*)si->m_lpszCPU) = ebxreg;
    *((DWORD*)(si->m_lpszCPU + 4)) = edxreg;
    *((DWORD*)(si->m_lpszCPU + 8)) = ecxreg;
    strcat(si->m_lpszCPU, " - ");

    unsigned long ulMaxSupportedLevel, ulMaxSupportedExtendedLevel;
    ulMaxSupportedLevel = eaxreg & 0xFFFF;

    __asm
    {
        mov eax, 0x80000000
        cpuid
        mov eaxreg, eax
    }
    ulMaxSupportedExtendedLevel = eaxreg;

    __asm
    {
        mov eax, 1
        cpuid
        mov eaxreg, eax
    }
    unsigned int uiFamily = (eaxreg >> 8) & 0xF;
    unsigned int uiModel = (eaxreg >> 4) & 0xF;

    switch (iBrand)
    {
    case 0x756E6547:    // "Genu"ineIntel
        switch (uiFamily)
        {
        case 3:
            break;
        case 4:
            break;
        case 5:
            break;
        case 6:
            switch (uiModel)
            {
            case 0:
            case 1:
            default:
                strcat(si->m_lpszCPU, "Pentium Pro");
                break;
            case 3:
            case 5:
                strcat(si->m_lpszCPU, "Pentium 2");
                break;
            case 6:
                strcat(si->m_lpszCPU, "Pentium Celeron");
                break;
            case 7:
            case 8:
            case 0xA:
            case 0xB:
                strcat(si->m_lpszCPU, "Pentium 3");
                break;
            }
            break;
        case 15:
            strcat(si->m_lpszCPU, "Pentium 4");
            break;
        default:
            strcat(si->m_lpszCPU, lpszUnknown);
            break;
        }
        break;
    case 0x68747541:    // "Auth"enticAMD
        switch (uiFamily)
        {
        case 4:
            switch (uiModel)
            {
            case 3:
            case 7:
            case 8:
            case 9:
                strcat(si->m_lpszCPU, "AMD 486");
                break;
            case 0xE:
            case 0xF:
                strcat(si->m_lpszCPU, "AMD 586");
                break;
            default:
                strcat(si->m_lpszCPU, "AMD Unknown (486 or 586)");
                break;
            }
        case 5:
            switch (uiModel)
            {
            case 0:
            case 1:
            case 2:
            case 3:
                strcat(si->m_lpszCPU, "AMD K5 5k86");
                break;
            case 6:
            case 7:
                strcat(si->m_lpszCPU, "AMD K6");
                break;
            case 8:
                strcat(si->m_lpszCPU, "AMD K6-2");
                break;
            case 9:
                strcat(si->m_lpszCPU, "AMD K6-3");
                break;
            case 0xD:
                strcat(si->m_lpszCPU, "AMD K6-2+ or K6-3+");
                break;
            default:
                strcat(si->m_lpszCPU, "AMD Unknown (K5 or K6)");
                break;
            }
            break;
        case 6:
            switch (uiModel)
            {
            case 1:
            case 2:
            case 4:
            case 6:
                strcat(si->m_lpszCPU, "AMD K-7 Athlon");
                break;
            case 3:
            case 7:
                strcat(si->m_lpszCPU, "AMD K-7 Duron");
                break;
            default:
                strcat(si->m_lpszCPU, "AMD K-7 Unknown");
                break;
            }
            break;
        default:
            strcat(si->m_lpszCPU, "AMD Unknown");
            break;
        }
        break;
    case 0x69727943:    // "Cyri"xInstead
    default:
        strcat(si->m_lpszCPU, lpszUnknown);
        break;
    }

    __int64 llFreq = GetCPUFrequency(50) / 1000000;
    wsprintf(lpszTemp, " %dMhz", (int)llFreq);
    strcat(si->m_lpszCPU, lpszTemp);
}

typedef HRESULT(WINAPI* DIRECTDRAWCREATE)(GUID*, LPDIRECTDRAW*, IUnknown*);
typedef HRESULT(WINAPI* DIRECTDRAWCREATEEX)(GUID*, VOID**, REFIID, IUnknown*);
typedef HRESULT(WINAPI* DIRECTINPUTCREATE)(HINSTANCE, DWORD, LPDIRECTINPUT*,
    IUnknown*);

// @ 0x00406110 - installed DirectX version (0x100 to 0x900), probing DLLs and interfaces. It is the
// Microsoft SDK's GetDXVersion, with the D3D9 check added.
//
// ORIGINAL BEHAVIOR, preserved (same as 5.2): several exit paths leave a DLL
// loaded or an interface without Release.
DWORD GetDXVersion()
{
    DIRECTDRAWCREATE     DirectDrawCreate = NULL;
    DIRECTDRAWCREATEEX   DirectDrawCreateEx = NULL;
    DIRECTINPUTCREATE    DirectInputCreate = NULL;
    HINSTANCE            hDDrawDLL = NULL;
    HINSTANCE            hDInputDLL = NULL;
    HINSTANCE            hD3D8DLL = NULL;
    HINSTANCE            hD3D9DLL = NULL;
    LPDIRECTDRAW         pDDraw = NULL;
    LPDIRECTDRAW2        pDDraw2 = NULL;
    LPDIRECTDRAWSURFACE  pSurf = NULL;
    LPDIRECTDRAWSURFACE3 pSurf3 = NULL;
    LPDIRECTDRAWSURFACE4 pSurf4 = NULL;
    DWORD                dwDXVersion = 0;
    HRESULT              hr;

    hDDrawDLL = LoadLibrary("DDRAW.DLL");
    if (hDDrawDLL == NULL)
    {
        dwDXVersion = 0;
        return dwDXVersion;
    }

    DirectDrawCreate = (DIRECTDRAWCREATE)GetProcAddress(hDDrawDLL, "DirectDrawCreate");
    if (DirectDrawCreate == NULL)
    {
        dwDXVersion = 0;
        FreeLibrary(hDDrawDLL);
        OutputDebugString("Couldn't LoadLibrary DDraw\r\n");
        return dwDXVersion;
    }

    hr = DirectDrawCreate(NULL, &pDDraw, NULL);
    if (FAILED(hr))
    {
        dwDXVersion = 0;
        FreeLibrary(hDDrawDLL);
        OutputDebugString("Couldn't create DDraw\r\n");
        return dwDXVersion;
    }

    dwDXVersion = 0x100;

    hr = pDDraw->QueryInterface(IID_IDirectDraw2, (VOID**)&pDDraw2);
    if (FAILED(hr))
    {
        pDDraw->Release();
        FreeLibrary(hDDrawDLL);
        OutputDebugString("Couldn't QI DDraw2\r\n");
        return dwDXVersion;
    }

    pDDraw2->Release();
    dwDXVersion = 0x200;

    // DirectX 3: DirectInput
    hDInputDLL = LoadLibrary("DINPUT.DLL");
    if (hDInputDLL == NULL)
    {
        OutputDebugString("Couldn't LoadLibrary DInput\r\n");
        pDDraw->Release();
        return dwDXVersion;
    }

    DirectInputCreate = (DIRECTINPUTCREATE)GetProcAddress(hDInputDLL,
        "DirectInputCreateA");
    if (DirectInputCreate == NULL)
    {
        FreeLibrary(hDInputDLL);
        FreeLibrary(hDDrawDLL);
        pDDraw->Release();
        OutputDebugString("Couldn't GetProcAddress DInputCreate\r\n");
        return dwDXVersion;
    }

    dwDXVersion = 0x300;
    FreeLibrary(hDInputDLL);

    // DirectX 5: IDirectDrawSurface3
    DDSURFACEDESC ddsd;
    ZeroMemory(&ddsd, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    ddsd.dwFlags = DDSD_CAPS;
    ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    hr = pDDraw->SetCooperativeLevel(NULL, DDSCL_NORMAL);
    if (FAILED(hr))
    {
        pDDraw->Release();
        FreeLibrary(hDDrawDLL);
        dwDXVersion = 0;
        OutputDebugString("Couldn't Set coop level\r\n");
        return dwDXVersion;
    }

    hr = pDDraw->CreateSurface(&ddsd, &pSurf, NULL);
    if (FAILED(hr))
    {
        pDDraw->Release();
        FreeLibrary(hDDrawDLL);
        dwDXVersion = 0;
        OutputDebugString("Couldn't CreateSurface\r\n");
        return dwDXVersion;
    }

    if (FAILED(pSurf->QueryInterface(IID_IDirectDrawSurface3,
        (VOID**)&pSurf3)))
    {
        pDDraw->Release();
        FreeLibrary(hDDrawDLL);
        return dwDXVersion;
    }

    dwDXVersion = 0x500;

    // DirectX 6: IDirectDrawSurface4
    if (FAILED(pSurf->QueryInterface(IID_IDirectDrawSurface4,
        (VOID**)&pSurf4)))
    {
        pDDraw->Release();
        FreeLibrary(hDDrawDLL);
        return dwDXVersion;
    }

    dwDXVersion = 0x600;
    pSurf->Release();
    pDDraw->Release();

    // DirectX 6.1: DirectMusic
    LPDIRECTMUSIC pDMusic = NULL;
    CoInitialize(NULL);
    hr = CoCreateInstance(CLSID_DirectMusic, NULL, CLSCTX_INPROC_SERVER,
        IID_IDirectMusic, (VOID**)&pDMusic);
    if (FAILED(hr))
    {
        OutputDebugString("Couldn't create CLSID_DirectMusic\r\n");
        FreeLibrary(hDDrawDLL);
        return dwDXVersion;
    }

    dwDXVersion = 0x601;
    pDMusic->Release();
    CoUninitialize();

    // DirectX 7: IDirectDraw7
    LPDIRECTDRAW7 pDD7;
    DirectDrawCreateEx = (DIRECTDRAWCREATEEX)GetProcAddress(hDDrawDLL,
        "DirectDrawCreateEx");
    if (NULL == DirectDrawCreateEx)
    {
        FreeLibrary(hDDrawDLL);
        return dwDXVersion;
    }

    if (FAILED(DirectDrawCreateEx(NULL, (VOID**)&pDD7, IID_IDirectDraw7,
        NULL)))
    {
        FreeLibrary(hDDrawDLL);
        return dwDXVersion;
    }

    dwDXVersion = 0x700;
    pDD7->Release();

    // DirectX 8: the mere existence of D3D8.DLL is enough
    hD3D8DLL = LoadLibrary("D3D8.DLL");
    if (hD3D8DLL == NULL)
    {
        FreeLibrary(hDDrawDLL);
        return dwDXVersion;
    }

    dwDXVersion = 0x800;

    // DirectX 9
    hD3D9DLL = LoadLibrary("D3D9.DLL");
    if (hD3D9DLL == NULL)
    {
        FreeLibrary(hDDrawDLL);
        FreeLibrary(hD3D8DLL);
        return dwDXVersion;
    }

    dwDXVersion = 0x900;

    FreeLibrary(hDDrawDLL);
    FreeLibrary(hD3D8DLL);
    FreeLibrary(hD3D9DLL);

    return dwDXVersion;
}

// @ 0x00406490 - fills the ER_SystemInfo: processor, physical memory, Windows and DirectX.
void GetSystemInfo(ER_SystemInfo* si)
{
    ZeroMemory(si, sizeof(ER_SystemInfo));

    GetCPUInfo(si);

    MEMORYSTATUS ms;
    ms.dwLength = sizeof(MEMORYSTATUS);
    GlobalMemoryStatus(&ms);
    si->m_iMemorySize = ms.dwTotalPhys;

    GetOSVersion(si);

    DWORD dwDX = GetDXVersion();
    wsprintf(si->m_lpszDxVersion, "Direct-X %d.%d", dwDX >> 8, dwDX & 0xFF);
}

// ---------------------------------------------------------------------------------------------
// Exception handler: records the failure in the log before the program crashes. 5.2 no longer has
// these functions (only the #include <eh.h> and the DeleteSocket declaration remain there); the names
// of the first three are our own.
// ---------------------------------------------------------------------------------------------

// @ 0x00406500 - writes the current thread's registers and the frame chain (EBP ->
// return address), up to 1024 levels or until an unreadable pointer.
static void WriteRegisterAndCallStack(void)
{
    CONTEXT Context;
    ZeroMemory(&Context, sizeof(CONTEXT));
    Context.ContextFlags = CONTEXT_FULL;
    GetThreadContext(GetCurrentThread(), &Context);

    g_ErrorReport.Write("<Register>\r\n");
    g_ErrorReport.Write("EAX : 0x%08X\tEBX : 0x%08X\tECX : 0x%08X\tEDX : 0x%08X\r\n", Context.Eax, Context.Ebx, Context.Ecx, Context.Edx);
    g_ErrorReport.Write("ESI : 0x%08X\tEDI : 0x%08X\tEBP : 0x%08X\tEIP : 0x%08X\r\n", Context.Esi, Context.Edi, Context.Ebp, Context.Eip);

    g_ErrorReport.Write("<Call Stack>\r\n");

    DWORD* pFrame = (DWORD*)Context.Ebp;
    for (int i = 0; i < 1024; ++i)
    {
        if (IsBadReadPtr(pFrame, sizeof(DWORD)))
        {
            break;
        }
        if (*pFrame == 0)
        {
            break;
        }

        g_ErrorReport.Write("0x%08X\r\n", pFrame[1]);
        pFrame = (DWORD*)*pFrame;
    }
}

// @ 0x00406600 - installed with set_terminate: C++ exception without a handler.
static void TerminateHandler(void)
{
    g_ErrorReport.AddSeparator();
    g_ErrorReport.Write("Abnormal program termination!!!\t\t");
    g_ErrorReport.WriteCurrentTime();
    WriteRegisterAndCallStack();
    g_ErrorReport.AddSeparator();

    DeleteSocket();
    ChangeDisplaySettings(NULL, 0);
    ShowCursor(TRUE);
}

// @ 0x00406650 - installed with _set_se_translator: Windows exception (SEH). Writes code,
// name, address, registers and stack, closes the socket, restores the video mode and rethrows
// as a C++ exception (the EXCEPTION_POINTERS pointer).
// "Expetion" is a typo in the original.
static void SeTranslator(unsigned int nCode, EXCEPTION_POINTERS* pExp)
{
    g_ErrorReport.AddSeparator();
    g_ErrorReport.Write("Exception !!!\t\t");
    g_ErrorReport.WriteCurrentTime();

    g_ErrorReport.Write("Expetion code : 0x%08X \"", pExp->ExceptionRecord->ExceptionCode);
    switch (pExp->ExceptionRecord->ExceptionCode)
    {
    case EXCEPTION_ACCESS_VIOLATION:
        g_ErrorReport.Write("Access violation");
        if (pExp->ExceptionRecord->ExceptionInformation[0] == 0)
        {
            g_ErrorReport.Write("- reading inaccessible 0x%08X", pExp->ExceptionRecord->ExceptionInformation[1]);
        }
        else
        {
            g_ErrorReport.Write("- writing inaccessible 0x%08X", pExp->ExceptionRecord->ExceptionInformation[1]);
        }
        break;
    case EXCEPTION_BREAKPOINT:
        g_ErrorReport.Write("Break point");
        break;
    case EXCEPTION_DATATYPE_MISALIGNMENT:
        g_ErrorReport.Write("Data type misalignment");
        break;
    case EXCEPTION_SINGLE_STEP:
        g_ErrorReport.Write("Single step");
        break;
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
        g_ErrorReport.Write("Bounds exceeded");
        break;
    case EXCEPTION_FLT_DENORMAL_OPERAND:
        g_ErrorReport.Write("Float denormal operand");
        break;
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
        g_ErrorReport.Write("Float divide by zero");
        break;
    case EXCEPTION_FLT_INEXACT_RESULT:
        g_ErrorReport.Write("Float inexact result");
        break;
    case EXCEPTION_FLT_INVALID_OPERATION:
        g_ErrorReport.Write("Float invalid operation");
        break;
    case EXCEPTION_FLT_OVERFLOW:
        g_ErrorReport.Write("Float overflow");
        break;
    case EXCEPTION_FLT_STACK_CHECK:
        g_ErrorReport.Write("Float stack check");
        break;
    case EXCEPTION_FLT_UNDERFLOW:
        g_ErrorReport.Write("Float underflow");
        break;
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
        g_ErrorReport.Write("Int divide by zero");
        break;
    case EXCEPTION_INT_OVERFLOW:
        g_ErrorReport.Write("Int overflow");
        break;
    case EXCEPTION_PRIV_INSTRUCTION:
        g_ErrorReport.Write("Priv instruction");
        break;
    case EXCEPTION_IN_PAGE_ERROR:
        g_ErrorReport.Write("In page error");
        break;
    case EXCEPTION_ILLEGAL_INSTRUCTION:
        g_ErrorReport.Write("Illegal instruction");
        break;
    case EXCEPTION_NONCONTINUABLE_EXCEPTION:
        g_ErrorReport.Write("Noncontinuable exception");
        break;
    case EXCEPTION_STACK_OVERFLOW:
        g_ErrorReport.Write("Stack overflow");
        break;
    case EXCEPTION_INVALID_DISPOSITION:
        g_ErrorReport.Write("Invalid disposition");
        break;
    default:
        g_ErrorReport.Write("Unknown exception");
        break;
    }
    g_ErrorReport.Write("\"\r\n");

    g_ErrorReport.Write("Address : 0x%08X\r\n", pExp->ExceptionRecord->ExceptionAddress);

    WriteRegisterAndCallStack();
    g_ErrorReport.AddSeparator();

    DeleteSocket();
    ChangeDisplaySettings(NULL, 0);
    ShowCursor(TRUE);

    throw pExp;
}

// @ 0x00406990 - installs the two handlers. The SEH translator is only called if the module is
// compiled with /EHa.
void AttachExceptionHandler(void)
{
    set_terminate(TerminateHandler);
    _set_se_translator(SeTranslator);
}
