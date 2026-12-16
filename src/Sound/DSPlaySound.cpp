// DSPlaySound.cpp - sound through DirectSound. Module 0x00404340-0x00404CB6 of the 0.97d binary.
//
// Ported in this file:
//   0x00404340  InitDirectSound
//   0x004044F0  CreateStaticBuffer
//   0x004048A0  FillBuffer
//   0x004048B0  LoadWaveFile
//   0x00404970  ReleaseBuffer
//   0x00404A20  FreeDirectSound
//   0x00404A50  SetHall
//   0x00404A60  PlayBuffer
//   0x00404B00  StopBuffer
//   0x00404B40  AllStopSound
//   0x00404B70  Set3DSoundPosition
//
// Names: DSPlaySound.cpp of 5.2. Body: 0.97d binary. 0.97d does NOT have RestoreBuffers,
// IsSoundPlaying, SetVolume nor SetMasterVolume (and LoadWaveFile does not apply volume).
//
// g_Enable3DSound is never written in the binary (only three reads): it is always false. The whole
// 3D branch - in CreateStaticBuffer, PlayBuffer, ReleaseBuffer and Set3DSoundPosition - is
// unreachable code, ported as is.
//
// Module globals (all defined here):
//   0x0057EFF8  g_dwBufferBytes
//   0x0057EFFC  BufferChannel[420]
//   0x0057F68C  Object3DSound[420][4]
//   0x005810CC  BufferName[420][64]
//   0x005879CC  g_lpDS3DListener
//   0x005879D0  g_lpDSBuffer[420][4]
//   0x00589414  MaxBufferChannel[420]
//   0x00589AA4  g_lpPropertySet[420]
//   0x0058A134  g_lpDS3DBuffer[420][4]
//   0x0058BB74  Enable3DSound[420]
//   0x0058BD18  g_EnableSound
//   0x0058BD19  g_Enable3DSound
//   0x0058BD1C  SoundLoadCount
//   0x0058BD20  g_lpDS
//   0x0058BD28  wavefile
// Outside: g_ErrorReport 0x055C4C48, g_hWnd 0x055C5054, Hero 0x08033C40, CameraAngle 0x088A35D8.

#include "stdafx.h"
#include <objbase.h>
#include <mmreg.h>
#include <dsound.h>
#include "Sound/DSwaveIO.h"
#include "Sound/DSPlaySound.h"
#include "Utilities/Log/ErrorReport.h"

#define SAFE_RELEASE(p) { if(p) { (p)->Release(); (p)=NULL; } }

bool                    g_EnableSound = false;
bool                    g_Enable3DSound = false;
int                     SoundLoadCount = 0;

LPDIRECTSOUND           g_lpDS = NULL;
LPDIRECTSOUND3DLISTENER g_lpDS3DListener;

LPDIRECTSOUNDBUFFER     g_lpDSBuffer[MAX_BUFFER][MAX_CHANNEL];
LPDIRECTSOUND3DBUFFER   g_lpDS3DBuffer[MAX_BUFFER][MAX_CHANNEL];

DWORD                   g_dwBufferBytes;

OBJECT*                 Object3DSound[MAX_BUFFER][MAX_CHANNEL];
char                    BufferName[MAX_BUFFER][64];
int                     BufferChannel[MAX_BUFFER];
int                     MaxBufferChannel[MAX_BUFFER];
bool                    Enable3DSound[MAX_BUFFER];

LPKSPROPERTYSET         g_lpPropertySet[MAX_BUFFER];

waveIO*                 wavefile = NULL;

// @ 0x00404340 - creates the IDirectSound, the primary buffer (22 kHz, 16 bits, stereo) and zeroes the
// buffer table.
//
// DELIBERATE DEVIATION: in the original lpDSBPrimary is NOT initialized. With g_Enable3DSound on
// the function jumps straight to the SAFE_RELEASE and would release stack garbage. The branch is unreachable
// (g_Enable3DSound is always false); here the pointer is born NULL so VS2022 compiles without a
// warning about an uninitialized variable.
HRESULT InitDirectSound(HWND hDlg)
{
    HRESULT             hr;
    DSBUFFERDESC        dsbdesc;
    LPDIRECTSOUNDBUFFER lpDSBPrimary = NULL;
    WAVEFORMATEX        wfx;

    if (g_Enable3DSound)
    {

    }
    else
    {
        CoInitialize(NULL);

        if (FAILED(hr = DirectSoundCreate(NULL, &g_lpDS, NULL)))
        {
            g_ErrorReport.Write("Init - DirectSoundCreate Error\r\n");
            return hr;
        }

        if (FAILED(hr = g_lpDS->SetCooperativeLevel(hDlg, DSSCL_PRIORITY)))
        {
            g_ErrorReport.Write("Init - DS SetCooperativeLevel Error\r\n");
            return hr;
        }

        ZeroMemory(&dsbdesc, sizeof(DSBUFFERDESC));
        dsbdesc.dwSize = sizeof(DSBUFFERDESC);
        dsbdesc.dwFlags = DSBCAPS_CTRL3D | DSBCAPS_PRIMARYBUFFER;
        if (FAILED(hr = g_lpDS->CreateSoundBuffer(&dsbdesc, &lpDSBPrimary, NULL)))
        {
            g_ErrorReport.Write("Init - DS CreateSoundBuffer Error\r\n");
            return hr;
        }

        if (FAILED(hr = lpDSBPrimary->QueryInterface(IID_IDirectSound3DListener,
            (VOID**)&g_lpDS3DListener)))
        {
            g_ErrorReport.Write("Init DS QueryInterface Error\r\n");
            return hr;
        }

        ZeroMemory(&wfx, sizeof(WAVEFORMATEX));
        wfx.wFormatTag = WAVE_FORMAT_PCM;
        wfx.nChannels = 2;
        wfx.nSamplesPerSec = 22050;
        wfx.wBitsPerSample = 16;
        wfx.nBlockAlign = wfx.wBitsPerSample / 8 * wfx.nChannels;
        wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

        if (FAILED(hr = lpDSBPrimary->SetFormat(&wfx)))
        {
            g_ErrorReport.Write("Init DS SetFormat Error\r\n");
            return hr;
        }

        for (int i = 0; i < MAX_BUFFER; ++i)
        {
            g_lpDSBuffer[i][0] = NULL;
            g_lpDSBuffer[i][1] = NULL;
            g_lpDSBuffer[i][2] = NULL;
            g_lpDSBuffer[i][3] = NULL;
        }
    }
    SAFE_RELEASE(lpDSBPrimary);
    g_EnableSound = true;
    return S_OK;
}

// @ 0x004044F0 - loads the .wav and creates the static buffer of channel 0 of the slot. Always returns 0,
// with or without error (the caller tests FAILED and never sees a failure).
//
// Differs from 5.2: on the three errors of the 3D branch it writes the log only once, and the ReadWaveData failure is
// tested as a bool (in 5.2 it is inside a FAILED that never fires).
static HRESULT CreateStaticBuffer(int Buffer, char* strFileName, int MaxChannel, bool Enable)
{
    HRESULT             hr;
    WAVEFORMATEX        wfx;
    DSBUFFERDESC        dsbdSecondary;
    DWORD               datasize;

    wavefile = new waveIO(INPUT);

    if (wavefile->LoadWaveHeader(strFileName) == false)
    {
        delete wavefile;
        return 0;
    }

    wfx = wavefile->GetWaveFormatEx();
    datasize = wavefile->GetDataSize();
    g_dwBufferBytes = datasize;

    memset(&dsbdSecondary, 0, sizeof(DSBUFFERDESC));

    dsbdSecondary.dwSize = sizeof(DSBUFFERDESC);
    dsbdSecondary.dwBufferBytes = datasize;

    if (Enable)
        dsbdSecondary.dwFlags = DSBCAPS_LOCHARDWARE | DSBCAPS_CTRL3D | DSBCAPS_STATIC;
    else
        // 0xE2: the DSBCAPS_CTRLDEFAULT | DSBCAPS_STATIC of the old SDK.
        dsbdSecondary.dwFlags = DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLFREQUENCY | DSBCAPS_STATIC;
    dsbdSecondary.lpwfxFormat = &wfx;

    if (FAILED(hr = g_lpDS->CreateSoundBuffer(&dsbdSecondary, &g_lpDSBuffer[Buffer][0], NULL)))
    {
        g_ErrorReport.Write("Failed to create Direct Sound buffer [%s]\r\n", strFileName);
        delete wavefile;
        return 0;
    }

    if (Enable)
    {
        if (FAILED(hr = g_lpDSBuffer[Buffer][0]->QueryInterface(IID_IDirectSound3DBuffer, (LPVOID*)&g_lpDS3DBuffer[Buffer][0])))
        {
            g_ErrorReport.Write("Failed to query for 3D Interface on Direct Sound buffer [%s]\r\n", strFileName);
            MessageBox(g_hWnd, "Failed to query for 3D Interface on Direct Sound buffer", NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
            delete wavefile;
            return 0;
        }

        if (FAILED(hr = g_lpDS3DBuffer[Buffer][0]->SetPosition(-2, 0, 2, DS3D_IMMEDIATE)))
        {
            g_ErrorReport.Write("Failed to set position of 3D buffer [%s]\r\n", strFileName);
            MessageBox(g_hWnd, "Failed to set position of 3D buffer", NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
            delete wavefile;
            return 0;
        }

        if (FAILED(hr = g_lpDS3DBuffer[Buffer][0]->QueryInterface(IID_IKsPropertySet, (void**)&g_lpPropertySet[Buffer])))
        {
            g_ErrorReport.Write("Failed to get Property Set Interface [%s]\r\n", strFileName);
            MessageBox(g_hWnd, "Failed to get Property Set Interface", NULL, MB_OK);
            SendMessage(g_hWnd, WM_DESTROY, 0, 0);
            delete wavefile;
            return 0;
        }
    }

    DWORD* lpPart1, * lpPart2;
    DWORD  dwPart1Size, dwPart2Size;

    if (FAILED(hr = g_lpDSBuffer[Buffer][0]->Lock(0, g_dwBufferBytes, (void**)&lpPart1, &dwPart1Size, (void**)&lpPart2, &dwPart2Size, 0)))
    {
        g_ErrorReport.Write("Failed to Lock Secondary buffer [%s]\r\n", strFileName);
        printf("Failed to Lock Secondary buffer\n");
        SAFE_RELEASE(g_lpDSBuffer[Buffer][0]);
        delete wavefile;
        return 0;
    }

    if (dwPart1Size != g_dwBufferBytes)
    {
        g_ErrorReport.Write("Couldn't Lock the whole buffer for some reason ... [%s]\r\n", strFileName);
        printf("Couldn't Lock the whole buffer for some reason ...\n");
        SAFE_RELEASE(g_lpDSBuffer[Buffer][0]);
        delete wavefile;
        return 0;
    }

    if (wavefile->ReadWaveData((char*)lpPart1, g_dwBufferBytes) == false)
    {
        g_ErrorReport.Write("Failed to read audio data [%s]\r\n", strFileName);
        printf("Failed to read audio data\n");
        SAFE_RELEASE(g_lpDSBuffer[Buffer][0]);
        delete wavefile;
        return 0;
    }

    if (FAILED(hr = g_lpDSBuffer[Buffer][0]->Unlock(lpPart1, g_dwBufferBytes, lpPart2, 0)))
    {
        g_ErrorReport.Write("Failed to UnLock Secondary buffer [%s]\r\n", strFileName);
        printf("Failed to UnLock Secondary buffer\n");
        SAFE_RELEASE(g_lpDSBuffer[Buffer][0]);
        delete wavefile;
        return 0;
    }
    delete wavefile;

    return S_OK;
}

// @ 0x004048A0 - empty in the binary: channels 1 to 3 of each slot are never created.
static HRESULT FillBuffer(int Buffer, int MaxChannel, bool Enable)
{
    return S_OK;
}

// @ 0x004048B0 - loads a .wav into slot Buffer, if the slot is still empty.
void LoadWaveFile(int Buffer, char* strFileName, int MaxChannel, bool Enable)
{
    if (!g_EnableSound)
        return;
    if (Buffer < 0)
        return;

    if (MaxBufferChannel[Buffer] > 0)
    {
        return;
    }

    if (!g_Enable3DSound)
    {
        Enable = false;
    }

    if (FAILED(CreateStaticBuffer(Buffer, strFileName, MaxChannel, Enable)))
    {
        return;
    }
    else if (FAILED(FillBuffer(Buffer, MaxChannel, Enable)))
    {
        return;
    }

    BufferChannel[Buffer] = 0;
    MaxBufferChannel[Buffer] = MaxChannel;
    Enable3DSound[Buffer] = Enable;
    strcpy(BufferName[Buffer], strFileName);

    SoundLoadCount++;
}

// @ 0x00404970 - releases the channels of the slot.
//
// ORIGINAL BEHAVIOR, preserved: the 3D test is Enable3DSound[i], indexed by the
// CHANNEL, not by the slot (same as 5.2). And the loop walks MaxBufferChannel channels, although only
// channel 0 is created.
HRESULT ReleaseBuffer(int Buffer)
{
    if (!g_EnableSound) return false;
    if (Buffer < 0) return false;

    for (int i = 0; i < MaxBufferChannel[Buffer]; i++)
    {
        SAFE_RELEASE(g_lpDSBuffer[Buffer][i]);
        if (Enable3DSound[i])
        {
            SAFE_RELEASE(g_lpDS3DBuffer[Buffer][i]);
        }
    }

    for (int i = 0; i < MAX_CHANNEL; i++)
        Object3DSound[Buffer][i] = 0;

    MaxBufferChannel[Buffer] = 0;

    SoundLoadCount--;

    return S_OK;
}

// @ 0x00404A20
void FreeDirectSound()
{
    if (!g_EnableSound) return;
    SAFE_RELEASE(g_lpDS);
    g_EnableSound = false;
}

// @ 0x00404A50 - only returns 1.
static HRESULT SetHall(int Buffer)
{
    return true;
}

// @ 0x00404A60 - plays the current channel of the slot. Does NOT check Buffer < MAX_BUFFER.
// This function does not advance BufferChannel: it only zeroes it when it exceeds MaxBufferChannel.
HRESULT PlayBuffer(int Buffer, OBJECT* Object, BOOL bLooped)
{
    if (!g_EnableSound) return false;
    if (Buffer < 0) return false;

    HRESULT hr;

    if (NULL == g_lpDSBuffer[Buffer][BufferChannel[Buffer]])
    {
        return E_FAIL;
    }

    DWORD dwLooped = bLooped ? DSBPLAY_LOOPING : 0L;

    if (FAILED(hr = g_lpDSBuffer[Buffer][BufferChannel[Buffer]]->Play(0, 0, dwLooped)))
    {
        return hr;
    }

    if (Enable3DSound[Buffer])
    {
        Object3DSound[Buffer][BufferChannel[Buffer]] = Object;
        SetHall(Buffer);
    }

    if (BufferChannel[Buffer] >= MaxBufferChannel[Buffer])
    {
        BufferChannel[Buffer] = 0;
    }
    return S_OK;
}

// @ 0x00404B00 - stops channel 0 of the slot and, if requested, rewinds to the start.
void StopBuffer(int Buffer, BOOL bResetPosition)
{
    if (!g_EnableSound)
        return;
    if (Buffer < 0)
        return;

    if (NULL == g_lpDSBuffer[Buffer][0])
        return;

    g_lpDSBuffer[Buffer][0]->Stop();

    if (bResetPosition)
        g_lpDSBuffer[Buffer][0]->SetCurrentPosition(0L);
}

// @ 0x00404B40
void AllStopSound(void)
{
    if (!g_EnableSound)
        return;

    for (int i = 0; i < MAX_BUFFER; ++i)
    {
        StopBuffer(i, true);
    }
}

// @ 0x00404B70 - positions the 3D sounds relative to the hero, rotated by the camera.
void Set3DSoundPosition()
{
    if (!g_EnableSound) return;

    if (g_Enable3DSound)
    {
        vec3_t Angle;
        float Matrix[3][4];
        Vector(0.f, 0.f, CameraAngle[2], Angle);
        AngleMatrix(Angle, Matrix);
        for (int i = 0; i < MAX_BUFFER; i++)
        {
            if (Enable3DSound[i])
            {
                for (int j = 0; j < MaxBufferChannel[i]; j++)
                {
                    if (Object3DSound[i][j])
                    {
                        vec3_t SoundPosition;
                        VectorCopy(Object3DSound[i][j]->Position, SoundPosition);
                        VectorSubtract(Hero->Object.Position, SoundPosition, SoundPosition);
                        VectorRotate(SoundPosition, Matrix, SoundPosition);
                        VectorScale(SoundPosition, 0.004f, SoundPosition);
                        g_lpDS3DBuffer[i][j]->SetPosition(-SoundPosition[0], 0.f, -SoundPosition[1], DS3D_IMMEDIATE);
                    }
                }
            }
        }
    }
}
