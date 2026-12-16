// Winmain.h - window, music, executable verification. Module starting at 0x00411F00 of the
// 0.97d binary (the module goes on beyond what is ported: see Winmain.cpp).
//
// Names and structure: Winmain.h / Winmain.cpp of 5.2. VALUES checked in the 0.97d binary.
#pragma once

// Client language. The order is that of the two 6-pointer tables in the binary (0x00553E78 and
// 0x00553E90); 5.2 has two more languages (PHILIPPINES, VIETNAMESE) that 0.97d does not have.
#define LANGUAGE_KOREAN         ( 0 )
#define LANGUAGE_ENGLISH        ( 1 )
#define LANGUAGE_TAIWANESE      ( 2 )
#define LANGUAGE_CHINESE        ( 3 )
#define LANGUAGE_JAPANESE       ( 4 )
#define LANGUAGE_THAILAND       ( 5 )
#define NUM_LANGUAGE            ( 6 )

// This binary is the CHINESE build: the static initializers 0x00411F00 and 0x00411F20
// read element [3] of each table (0x00553E84 -> "Chs", 0x00553E9C -> "chinese").
#define SELECTED_LANGUAGE       ( LANGUAGE_CHINESE )

extern HDC       g_hDC;                 // 0x055C505C
extern HGLRC     g_hRC;                 // 0x055C5060
extern bool      Destroy;               // 0x055C5070
extern bool      Hack;                  // 0x055C5078

extern int       m_MusicOnOff;          // 0x055C4E94
extern char      Mp3FileName[256];      // 0x055C4D5C

extern char*     Language;              // 0x055C4EA8
extern char*     lpszLocale;            // 0x055C4D58

extern HANDLE    g_hMainExe;            // 0x00554130
extern int       g_iScreenSaverOldValue;    // 0x0055412C (valor inicial 900)

extern char      g_szSavedAccountID[11];    // 0x055C4BF8
extern char      m_ExeVersion[12];          // 0x055C4C04
extern char      m_Version[11];             // 0x055C4C10
extern char      g_lpszCmdURL[50];          // 0x055C4E5C
extern int       g_iResolutionIndex;        // 0x055C4E90
extern BYTE*     MemoryDump[3];             // 0x055C4E98
extern int       g_iSoundOnOff;             // 0x055C5040
extern char      g_szPartitionName[64];     // 0x055C5094
extern int       g_iTextOut;                // 0x055C50D4

// Own messages (names and values from 5.2: WSclient.h and Winmain.h; checked in the SUBs of the
// WndProcWz dispatch at 0x00414217 / 0x0041422E / 0x00414242).
#define WM_ASYNCSELECTMSG       ( WM_USER + 0 )         // 0x400: WSAAsyncSelect of SocketClient (in 5.2 in WSclient.h)
#define WM_USER_MEMORYHACK      ( WM_USER + 1 )         // 0x401
#define WM_NPROTECT_EXIT_TWO    ( WM_USER + 10001 )     // 0x2B11

// From WinMain (0x0041DD60).
#define HACK_TIMER              ( 1000 )    // SetTimer of 20 s (0x0041E658)
#define WINDOWMINIMIZED_TIMER   ( 1001 )    // SetTimer of 1 s (0x00420730, 0x004211C8)

extern HINSTANCE g_hInst;                   // 0x055C5058
extern int       RandomTable[100];          // 0x055C4EB0
extern BOOL      g_bMinimizedEnabled;       // 0x055C5074
extern int       g_iNoMouseTime2;           // 0x055C507C (name from the 97d offsets table)
extern int       g_iNoMouseTime;            // 0x055C5080 (idem)
extern int       g_iInactiveWarning;        // 0x055C5084
extern bool      g_bWndActive;              // 0x055C5088 (1 byte: mov cl, byte ptr at 0x00420FA1)
extern BOOL      g_bMinimizedHackSent;      // 0x055C50D8 (own name: SendHackingChecked(1, 0) already sent)

// From WndProcWz (0x00414190).
extern bool      g_bIMEComposition;         // 0x055C5071 (own name)
extern bool      HangulDelete;              // 0x055C5089
extern int       Hangul;                    // 0x055C508C
extern bool      g_bEnterPressed;           // 0x055C5090

// 0x00553EB4 - charset of the WinMain fonts (Ghidra name). Only DECLARED: the initial value
// (.data) was not checked. It sits right after the lpszLanguage / lpszLocaleName tables; it is the
// address of an element [3] (= SELECTED_LANGUAGE) of a 6-DWORD table at 0x00553EA8 -
// probably g_dwCharSet[NUM_LANGUAGE], to be confirmed.
extern DWORD     g_dwFontCharSet;

// @ 0x00414190 - window procedure.
LRESULT CALLBACK WndProcWz(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

void StopMp3(char* Name, BOOL bEnforce = FALSE);                // @ 0x00411FB0
void PlayMp3(char* Name, BOOL bEnforce = FALSE);                // @ 0x00412050
void CloseHack(HWND shWnd, bool Flag);                          // @ 0x004121B0
void CheckHack(void);                                           // @ 0x00412230
GLvoid KillGLWindowEx(GLvoid);                                  // @ 0x004122B0 (KillGLWindow na 5.2)
BOOL GetFileNameOfFilePath(char* lpszFile, char* lpszPath);     // @ 0x004123A0
BOOL OpenMainExe(void);                                         // @ 0x00412490
void CloseMainExe(void);                                        // @ 0x004124E0
WORD DecryptCheckSumKey(WORD wSource);                          // @ 0x004124F0
DWORD GenerateCheckSum(BYTE* pbyBuffer, DWORD dwSize, WORD wKey);   // @ 0x00412510
DWORD GetCheckSum(WORD wKey);                                   // @ 0x004125A0
BOOL GetFileVersion(char* lpszFileName, WORD* pwVersion);      // @ 0x00413CC0
// C++ overload of the DestroyWindow(HWND) API, as in 5.2 (see Winmain.cpp).
void DestroyWindow();                                           // @ 0x00413D80
bool CreateOpenglWindowEx(void);                                // @ 0x0041D1A0 (CreateOpenglWindow na 5.2)
HWND StartWindowEx(HINSTANCE hCurrentInst, int nCmdShow);       // @ 0x0041D360 (StartWindow na 5.2)
BOOL LoadPartitionInf(char* lpszFileName);                      // @ 0x0041D410
BOOL OpenInitFile(void);                                        // @ 0x0041D550
BOOL Util_CheckOption(char* lpszCommandLine, unsigned char cOption, char* lpszString);  // @ 0x0041D910
BOOL UpdateFile(char* lpszOld, char* lpszNew);                  // @ 0x0041D9C0
BOOL UpdateMuExe(void);                                         // @ 0x0041DA20
BOOL GetConnectServerInfo(PSTR szCmdLine, char* lpszURL, WORD* pwPort);  // @ 0x0041DCC0
// WinMain (@ 0x0041DD60) already comes declared by windows.h.
