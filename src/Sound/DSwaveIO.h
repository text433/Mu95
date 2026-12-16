// DSwaveIO.h - waveIO, .wav reader via mmio. Module 0x00404CC0-0x00404FC7 of the 0.97d binary.
//
// vtable 0x0054D4C0 (only the virtual destructor). Object of 0x2C bytes (CreateStaticBuffer @
// 0x004044F0 does `new` of 0x2C):
//
//   +0x00  vptr
//   +0x04  m_hmmio
//   +0x08  m_wfex           (18 bytes + 2 of alignment)
//   +0x1C  m_DataSize
//   +0x20  m_DataLeft
//   +0x24  m_SilentSample
//   +0x28  m_IO
//
// Names and structure: DSwaveIO.h from 5.2. 0.97d only has the read side: WriteWaveHeader and
// WriteWaveData do not exist in the binary.
#pragma once

#define INPUT   0
#define OUTPUT  1

class waveIO
{
public:
    waveIO(bool IO);
    virtual ~waveIO();
    bool LoadWaveHeader(char* szFilename);

    // Inlined in the destructor (0x00404D00); does not exist as a function in the binary.
    bool CloseWaveFile()
    {
        if (m_hmmio)
            mmioClose(m_hmmio, 0);
        return true;
    }

    WAVEFORMATEX GetWaveFormatEx() { return m_wfex; }
    bool ReadWaveData(char* buffer, int nSizeOfBuffer);
    int GetDataSize() { return m_DataSize; }

private:
    HMMIO           m_hmmio;
    WAVEFORMATEX    m_wfex;
    int             m_DataSize;
    int             m_DataLeft;
    int             m_SilentSample;
    bool            m_IO;
};

C_ASSERT(sizeof(waveIO) == 0x2C);
