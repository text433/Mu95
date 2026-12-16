// StreamPacketEngine.h - CStreamPacketEngine, the outgoing packet builder.
//
// Header-only class: in the 0.97d binary all methods appear inlined in whoever sends
// (e.g. 0x00401950, 0x00401AE0). Only the destructor exists as a function (0x00403300, which just
// rewrites the vtable 0x0054D460; its callers are the unwind funclets) and the "scalar deleting
// destructor" (0x004036D0).
//
// Layout of the local object (0x408 bytes on the stack): +0 vptr, +4 m_wSize, +6 m_byBuffer[1024].
//
// Names and structure: StreamPacketEngine.h from 5.2. Differences in 0.97d, checked in the binary:
//   - the buffer has 1024 bytes (2048 in 5.2);
//   - (the constructor calls Clear(), as in 5.2: in GetCheckSum, compiled without optimization, the
//     inlined constructor writes the vtable and m_wSize = 0 at 0x00412630, before Init; in the
//     optimized functions this dead write disappears);
//   - End() writes the size of a C2 packet as a direct WORD (5.2 swaps the bytes).
//
// Include through wsclientinline.h, which defines the SendPacket used in Send().
#pragma once

#define MAX_SPE_BUFFERSIZE  (1024)
#define SIZE_SPE_XORFILTER  (32)

class CStreamPacketEngine
{
public:
    CStreamPacketEngine()
    {
        Clear();
    }
    virtual ~CStreamPacketEngine() {}
    void Clear(void)
    {
        m_wSize = 0;
    }

protected:
    WORD m_wSize;
    BYTE m_byBuffer[MAX_SPE_BUFFERSIZE];

    // Packet assembly
public:
    __forceinline void Init(BYTE byType, BYTE byHeadCode)
    {
        Clear();
        AddData(&byType, sizeof(BYTE), FALSE);
        switch (byType)
        {
        case 0xC1:
            AddData(&m_wSize, 1, FALSE);
            break;
        case 0xC2:
            AddData(&m_wSize, 2, FALSE);
            break;
        default:
            return;
        }
        AddData(&byHeadCode, sizeof(BYTE), FALSE);
    }
    __forceinline void* End(void)
    {
        switch (m_byBuffer[0])
        {
        case 0xC1:
            memcpy(&m_byBuffer[1], &m_wSize, 1);
            break;
        case 0xC2:
            // 0x004019F3: `mov cx,[m_wSize]` / `mov word [buf+1],cx` - no byte swap.
            memcpy(&m_byBuffer[1], &m_wSize, 2);
            break;
        default:
            return (NULL);
        }

        return (GetBuffer());
    }
protected:
    __forceinline void XorData(int iStart, int iEnd, int iDir = 1)
    {
        BYTE byXorFilter[SIZE_SPE_XORFILTER] =
        {
            0xE7, 0x6D, 0x3A, 0x89, 0xBC, 0xB2, 0x9F, 0x73,
            0x23, 0xA8, 0xFE, 0xB6, 0x49, 0x5D, 0x39, 0x5D,
            0x8A, 0xCB, 0x63, 0x8D, 0xEA, 0x7D, 0x2B, 0x5F,
            0xC3, 0xB1, 0xE9, 0x83, 0x29, 0x51, 0xE8, 0x56
        };

        for (int i = iStart; i != iEnd; i += iDir)
        {
            m_byBuffer[i] ^= (m_byBuffer[i - 1] ^ byXorFilter[i % SIZE_SPE_XORFILTER]);
        }
    }
public:
    __forceinline void AddData(void* pSrc, WORD wSize, BOOL bXor = TRUE)
    {
        if (m_wSize + wSize > MAX_SPE_BUFFERSIZE)
        {
            return;
        }
        memcpy(&(m_byBuffer[m_wSize]), pSrc, wSize);
        if (bXor)
        {
            XorData((int)m_wSize, (int)m_wSize + wSize);
        }
        m_wSize += wSize;
    }
    // Read at 0x00414DDE (SendCheck inlined in WndProcWz): zeroes wSize bytes of a 1024-byte buffer
    // on the stack (REP STOSD/STOSB) and calls AddData with the default bXor (TRUE).
    __forceinline void AddNullData(WORD wSize)
    {
        BYTE byBuffer[MAX_SPE_BUFFERSIZE];
        ZeroMemory(byBuffer, wSize);
        AddData(byBuffer, wSize);
    }
template <class T>
    __forceinline CStreamPacketEngine& operator << (T Data)
    {
        AddData(&Data, sizeof(T));
        return (*this);
    }

    // Query
    int GetSize(void)
    {
        return (m_wSize);
    }
    void* GetBuffer(void)
    {
        return (m_byBuffer);
    }

    // Send
    __forceinline void Send(BOOL bEncrypt = FALSE)
    {
        End();
        SendPacket((char*)m_byBuffer, m_wSize, bEncrypt);
    }
};
