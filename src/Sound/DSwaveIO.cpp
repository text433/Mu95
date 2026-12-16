// DSwaveIO.cpp - waveIO, .wav reader via mmio. Module 0x00404CC0-0x00404FC7 of the 0.97d binary.
//
// Ported in this file:
//   0x00404CC0  waveIO::waveIO
//   0x00404CE0  "scalar deleting destructor" (compiler-generated)
//   0x00404D00  waveIO::~waveIO
//   0x00404D30  waveIO::LoadWaveHeader
//   0x00404F40  waveIO::ReadWaveData
//
// Names: DSwaveIO.cpp from 5.2. Body: 0.97d binary - identical to 5.2's in these functions.

#include "stdafx.h"
#include "Sound/DSwaveIO.h"

// @ 0x00404CC0
waveIO::waveIO(bool IO)
{
    m_IO = IO;
    m_hmmio = NULL;
    m_SilentSample = 0;
}

// @ 0x00404D00
waveIO::~waveIO()
{
    CloseWaveFile();
}

// @ 0x00404D30 - opens the .wav, checks RIFF/WAVE/PCM and stops at the start of the 'data' block.
bool waveIO::LoadWaveHeader(char* szFilename)
{
    MMCKINFO        ckOutRIFF;
    MMCKINFO        ckOut;

    if (m_IO != INPUT)
        return false;

    m_hmmio = mmioOpen(szFilename, NULL, MMIO_ALLOCBUF | MMIO_READ);
    if (m_hmmio == NULL)
    {
        printf("Cannot find file %s\n", szFilename);
        return false;
    }

    if (mmioDescend(m_hmmio, &ckOutRIFF, NULL, 0) != 0)
    {
        mmioClose(m_hmmio, 0);
        printf("Cannot read file!\n");
        return false;
    }

    if ((ckOutRIFF.ckid != FOURCC_RIFF) ||
        (ckOutRIFF.fccType != mmioFOURCC('W', 'A', 'V', 'E')))
    {
        mmioClose(m_hmmio, 0);
        printf("Bad Wave Format!\n");
        return false;
    }

    ckOut.ckid = mmioFOURCC('f', 'm', 't', ' ');
    if (mmioDescend(m_hmmio, &ckOut, &ckOutRIFF, MMIO_FINDCHUNK) != 0)
    {
        mmioClose(m_hmmio, 0);
        printf("Bad Riff Format!\n");
        return false;
    }

    // Reads only sizeof(PCMWAVEFORMAT) (16 bytes) into the WAVEFORMATEX; cbSize stays as it was.
    if (mmioRead(m_hmmio, (char*)&m_wfex, sizeof(PCMWAVEFORMAT)) == -1)
    {
        mmioClose(m_hmmio, 0);
        printf("Bad Riff Format!\n");
        return false;
    }

    if (m_wfex.wBitsPerSample == 8)
    {
        m_SilentSample = 128;
    }

    if (m_wfex.wFormatTag != WAVE_FORMAT_PCM)
    {
        mmioClose(m_hmmio, 0);
        printf("UnSupported Wave Format!\n");
        return false;
    }

    if (mmioAscend(m_hmmio, &ckOut, 0) != 0)
    {
        mmioClose(m_hmmio, 0);
        printf("Cannot read file!\n");
        return false;
    }

    ckOut.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (mmioDescend(m_hmmio, &ckOut, &ckOutRIFF, MMIO_FINDCHUNK) != 0)
    {
        mmioClose(m_hmmio, 0);
        MessageBox(0, "Bad Format in Wave file!", "WaveLoad", MB_OK | MB_ICONSTOP);
        return FALSE;
    }

    m_DataSize = ckOut.cksize;
    m_DataLeft = m_DataSize;

    return true;
}

// @ 0x00404F40 - reads nSizeOfBuffer bytes of audio; if less than that is left in the file, it zeroes the
// buffer first and reads only what remains.
bool waveIO::ReadWaveData(char* buffer, int nSizeOfBuffer)
{
    int nBytesToRead;
    int hResult;

    if (m_IO != INPUT)
        return false;

    if (m_DataLeft < nSizeOfBuffer)
    {
        nBytesToRead = m_DataLeft;
        memset(buffer, 0, nSizeOfBuffer);
    }
    else
        nBytesToRead = nSizeOfBuffer;

    hResult = mmioRead(m_hmmio, buffer, nBytesToRead);

    if (hResult < nBytesToRead)
    {
        printf("hResult is %d", hResult);
        printf("Failed to read audio data\n");
        mmioClose(m_hmmio, 0);
        return false;
    }
    else
    {
        m_DataLeft = (m_DataLeft - nBytesToRead);
    }

    return true;
}
