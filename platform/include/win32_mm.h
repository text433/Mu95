#pragma once
// Multimedia part of the Win32 layer: MCI music (played through SDL_mixer) and the WAVE/mmio types.
typedef DWORD MCIERROR;
typedef DWORD FOURCC;
WINEXTERN MCIERROR mciSendStringA(LPCSTR cmd, LPSTR ret, UINT retLen, HWND cb);
#define mciSendString mciSendStringA
WINEXTERN BOOL mciGetErrorStringA(MCIERROR e, LPSTR s, UINT n);
#define mciGetErrorString mciGetErrorStringA
#define WAVE_FORMAT_PCM 1
#pragma pack(push, 1)
typedef struct tWAVEFORMATEX { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample, cbSize; } WAVEFORMATEX, *LPWAVEFORMATEX;
typedef struct waveformat_tag { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign; } WAVEFORMAT;
typedef struct pcmwaveformat_tag { WAVEFORMAT wf; WORD wBitsPerSample; } PCMWAVEFORMAT;
#pragma pack(pop)
typedef struct _MMCKINFO { FOURCC ckid; DWORD cksize; FOURCC fccType; DWORD dwDataOffset, dwFlags; } MMCKINFO, *LPMMCKINFO;
#define mmioFOURCC(a, b, c, d) ((DWORD)(BYTE)(a) | ((DWORD)(BYTE)(b) << 8) | ((DWORD)(BYTE)(c) << 16) | ((DWORD)(BYTE)(d) << 24))
#define FOURCC_RIFF mmioFOURCC('R', 'I', 'F', 'F')
#define MMIO_READ 0x0
#define MMIO_ALLOCBUF 0x00010000
#define MMIO_FINDCHUNK 0x0010
#define MMIO_FINDRIFF 0x0020
#define SEEK_SET_MMIO 0
WINEXTERN HMMIO mmioOpenA(LPSTR name, void* info, DWORD flags);
#define mmioOpen mmioOpenA
WINEXTERN UINT mmioClose(HMMIO h, UINT flags);
WINEXTERN LONG mmioRead(HMMIO h, char* buf, LONG n);
WINEXTERN LONG mmioSeek(HMMIO h, LONG off, int origin);
WINEXTERN UINT mmioDescend(HMMIO h, LPMMCKINFO ck, const MMCKINFO* parent, UINT flags);
WINEXTERN UINT mmioAscend(HMMIO h, LPMMCKINFO ck, UINT flags);
#define MMSYSERR_NOERROR 0
#define TIMERR_NOERROR 0
