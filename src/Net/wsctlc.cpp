// wsctlc.cpp - CWsctlc, the client socket. Module 0x0043CB00-0x0043D057 of the 0.97d binary.
//
// Ported in this file:
//   0x0043CB00  CWsctlc::CWsctlc
//   0x0043CB40  CWsctlc::Startup
//   0x0043CC00  CWsctlc::Create
//   0x0043CCA0  CWsctlc::Close
//   0x0043CCD0  CWsctlc::GetSocket
//   0x0043CCE0  CWsctlc::Connect
//   0x0043CDE0  CWsctlc::FDWriteSend
//   0x0043CE70  CWsctlc::LogHexPrintS
//   0x0043CE80  CWsctlc::nRecv
//   0x0043CFA0  CWsctlc::PushReadMsg
//   0x0043D020  CWsctlc::GetReadMsg
//
// Names: WSctlc.cpp from 5.2, except PushReadMsg (own). Body: 0.97d binary.
//
// The error texts shown in MessageBox are Korean (EUC-KR) embedded in the binary; they stay
// here as bytes. The SocketClient object (0x055C51F0) is defined in globals.cpp: in the binary its
// static initialization (0x00422E00) is in another module.
//
// Module global: DAT_05D9B360.

#include "stdafx.h"
#include "Net/wsctlc.h"
#include "Utilities/Log/ErrorReport.h"

int DAT_05D9B360;

// @ 0x0043CB00
CWsctlc::CWsctlc(void)
{
    memset(m_RecvStack, 0, sizeof(m_RecvStack));
    m_LogPrint = 0;
    m_logfp = NULL;
}

// @ 0x0043CB40 - starts Winsock and requires version 2.2.
BOOL CWsctlc::Startup()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        g_ErrorReport.Write("Winsock DLL Initialize error.\r\n");
        // 0x00554780: "WINSOCK DLL <initialization> <error>"
        MessageBox(NULL, "WINSOCK DLL \xc3\xca\xb1\xe2\xc8\xad \xbf\xa1\xb7\xaf", "Error", MB_OK);
        return FALSE;
    }

    if (LOBYTE(wsaData.wVersion) != 2 || HIBYTE(wsaData.wVersion) != 2)
    {
        WSACleanup();
        g_ErrorReport.Write("Winsock version low.\r\n");
        // 0x0055474C: "The WINSOCK version is low."
        MessageBox(NULL, "WINSOCK \xb9\xf6\xc0\xfc\xc0\xcc \xb3\xb7\xbd\xc0\xb4\xcf\xb4\xd9.", "Error", MB_OK);
        return FALSE;
    }

    m_socket = NULL;
    m_iMaxSockets = wsaData.iMaxSockets;
    LogPrintOn();

    return TRUE;
}

// Empty. In the binary the Startup call (0x0043CBB7, `mov ecx,esi`) falls on the shared empty
// function 0x00403A20; in 5.2 the body of LogPrintOn is all #ifdef _DEBUG.
void CWsctlc::LogPrintOn()
{
}

// @ 0x0043CC00 - creates the TCP socket and stores the window that will receive the notifications.
int CWsctlc::Create(HWND hWnd)
{
    m_socket = socket(PF_INET, SOCK_STREAM, 0);
    DAT_05D9B360 = 0;

    if (m_socket == INVALID_SOCKET)
    {
        char lpszMessage[128];
        // 0x005547B8: "<error creating the socket> %d"
        wsprintf(lpszMessage, "\xbc\xd2\xc4\xcf \xbb\xfd\xbc\xba \xbf\xa1\xb7\xaf %d", WSAGetLastError());
        g_ErrorReport.Write(lpszMessage);
        g_ErrorReport.Write("\r\n");
        MessageBox(NULL, lpszMessage, "Error", MB_OK);
        return FALSE;
    }

    m_hWnd = hWnd;

    return TRUE;
}

// @ 0x0043CCA0
BOOL CWsctlc::Close()
{
    DAT_05D9B360 = 0;

    closesocket(m_socket);
    m_socket = INVALID_SOCKET;

    return TRUE;
}

// @ 0x0043CCD0
SOCKET CWsctlc::GetSocket()
{
    return m_socket;
}

// @ 0x0043CCE0 - connects (by IP or by name) and requests notifications of read, write and
// close in the WinMsgNum message. Returns 2 if the name does not resolve.
int CWsctlc::Connect(char* ip_addr, unsigned short port, DWORD WinMsgNum)
{
    sockaddr_in addr;
    int         nResult;

    if (m_hWnd == NULL)
    {
        // 0x005547CC: "<window handle error>"
        MessageBox(NULL, "\xc0\xa9\xb5\xb5\xbf\xec \xc7\xda\xb5\xe9 \xbf\xa1\xb7\xaf", "Error", MB_OK);
        return FALSE;
    }

    addr.sin_family = PF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip_addr);

    if (addr.sin_addr.s_addr == INADDR_NONE)
    {
        hostent* host = gethostbyname(ip_addr);
        if (host == NULL)
        {
            return 2;
        }
        memcpy(&addr.sin_addr, host->h_addr_list[0], host->h_length);
    }

    nResult = connect(m_socket, (sockaddr*)&addr, sizeof(sockaddr_in));
    if (nResult == SOCKET_ERROR)
    {
        if (WSAGetLastError() != WSAEWOULDBLOCK)
        {
            closesocket(m_socket);
            return FALSE;
        }
    }

    nResult = WSAAsyncSelect(m_socket, m_hWnd, WinMsgNum, FD_READ | FD_WRITE | FD_CLOSE);
    if (nResult == SOCKET_ERROR)
    {
        closesocket(m_socket);
        return FALSE;
    }

    return TRUE;
}

// @ 0x0043CDE0 - sends what was left in m_SendBuf when the socket signals it can write.
//
// ORIGINAL BEHAVIOR, preserved: after a partial send the size requested from send
// is m_nSendBufLen - nDx with m_nSendBufLen ALREADY discounted - the discount is applied twice and the
// rest of the buffer is not sent in full.
int CWsctlc::FDWriteSend()
{
    int nResult;
    int nDx = 0;

    while (m_nSendBufLen > 0)
    {
        nResult = send(m_socket, (char*)m_SendBuf + nDx, m_nSendBufLen - nDx, 0);
        if (nResult == SOCKET_ERROR)
        {
            if (WSAGetLastError() != WSAEWOULDBLOCK)
            {
                Close();
                return FALSE;
            }
            else
            {
                break;
            }
        }
        else
        {
            if (nResult <= 0)
            {
                Close();
                return FALSE;
            }
            if (m_LogPrint)
            {
                LogHexPrintS(m_SendBuf, nResult);
            }
        }
        nDx += nResult;
        m_nSendBufLen -= nResult;
    }

    return TRUE;
}

// @ 0x0043CE70 - empty in the binary (`ret 8`): the packet log was compiled out.
void CWsctlc::LogHexPrintS(BYTE* buf, int size)
{
}

// @ 0x0043CE80 - reads from the socket into m_RecvBuf and splits into packets (C1/C3 with 1-byte
// size, C2/C4 with 2), queueing each one whole. Returns 1 if nothing arrived, 3 if there is not yet
// a complete header, 0 otherwise.
//
// Differs from 5.2: does not test full buffer before recv, does not distinguish WSAEWOULDBLOCK (only calls
// WSAGetLastError) and the queue is the vector m_RecvStack.
int CWsctlc::nRecv()
{
    int nResult;

    nResult = recv(m_socket, (char*)m_RecvBuf + m_nRecvBufLen, MAX_RECVBUF - m_nRecvBufLen, 0);

    if (nResult == 0)
    {
        return 1;
    }
    if (nResult == SOCKET_ERROR)
    {
        WSAGetLastError();
        return 1;
    }

    m_nRecvBufLen += nResult;
    if (m_nRecvBufLen < 3) return 3;

    int lOfs = 0;
    int size = 0;

#ifdef CUSTOM_FIX_RECV_BOUNDS
    // CUSTOM (CUSTOM_FIX_RECV_BOUNDS): 0x0043CE80 - framing of the received stream (audit C11). The original:
    // size 0 returns without consuming anything, so the buffer never drains and the queue hangs; a packet larger
    // than MAX_RECVBUF never fits, the buffer fills up and recv(len 0) looks like a closed connection; a header cut
    // at the end of the buffer is read with stale bytes; the leftover is moved with an overlapping memcpy. Here: an
    // incomplete header waits for the next recv, a size smaller than the header or larger than MAX_RECVBUF drops
    // the buffer (as an unknown header already did), and the leftover goes to the front with memmove.
    // SECURITY FIX (2026-12-03).
    while (m_nRecvBufLen > 0)
    {
        BYTE* p = m_RecvBuf + lOfs;
        int Header;
        if (p[0] == 0xC1 || p[0] == 0xC3)
        {
            Header = 2;
        }
        else if (p[0] == 0xC2 || p[0] == 0xC4)
        {
            Header = 3;
        }
        else
        {
            m_nRecvBufLen = 0;
            return FALSE;
        }

        if (m_nRecvBufLen < Header)
        {
            break;
        }

        size = (Header == 2) ? (int)p[1] : (((int)p[1]) << 8) + p[2];
        if (size <= Header || size > MAX_RECVBUF)
        {
            m_nRecvBufLen = 0;
            return FALSE;
        }
        if (size > m_nRecvBufLen)
        {
            break;
        }

        PushReadMsg(p, size);
        if (m_LogPrint)
        {
            LogHexPrintS(p, size);
        }
        lOfs += size;
        m_nRecvBufLen -= size;
    }

    if (lOfs > 0 && m_nRecvBufLen > 0)
    {
        memmove(m_RecvBuf, m_RecvBuf + lOfs, m_nRecvBufLen);
    }
    return 0;
#else
    while (1)
    {
        if (m_RecvBuf[lOfs] == 0xC1 || m_RecvBuf[lOfs] == 0xC3)
        {
            size = (int)m_RecvBuf[lOfs + 1];
        }
        else if (m_RecvBuf[lOfs] == 0xC2 || m_RecvBuf[lOfs] == 0xC4)
        {
            size = (((int)(m_RecvBuf[lOfs + 1])) << 8) + m_RecvBuf[lOfs + 2];
        }
        else
        {
            m_nRecvBufLen = 0;
            return FALSE;
        }

        if (size <= 0)
        {
            return FALSE;
        }
        else if (size <= m_nRecvBufLen)
        {
            PushReadMsg(m_RecvBuf + lOfs, size);
            if (m_LogPrint)
            {
                LogHexPrintS((BYTE*)(m_RecvBuf + lOfs), size);
            }
            lOfs += size;
            m_nRecvBufLen -= size;
            if (m_nRecvBufLen <= 0)
            {
                break;
            }
        }
        else
        {
            if (lOfs > 0)
            {
                if (m_nRecvBufLen < 1)
                {
                    break;
                }
                else
                {
                    memcpy(m_RecvBuf, m_RecvBuf + lOfs, m_nRecvBufLen);
                }
            }
            break;
        }
    }

    return 0;
#endif
}

// @ 0x0043CFA0 - copies the packet to the first free position of the queue. Returns 0 if it fit,
// 1 if the queue is full (the packet is lost), 2 if the packet is larger than the buffer.
int CWsctlc::PushReadMsg(BYTE* buf, int size)
{
    if (size > MAX_RECVBUF)
    {
        return 2;
    }

    for (int i = 0; i < MAX_RECVSTACK; i++)
    {
        if (m_RecvStack[i].used == 0)
        {
            m_RecvStack[i].used = 1;
            m_RecvStack[i].len = size;
            memcpy(m_RecvStack[i].buf, buf, size);
            return 0;
        }
    }

    return 1;
}

// @ 0x0043D020 - first occupied packet of the queue (from position 0), already marked as
// free; NULL if there is none.
BYTE* CWsctlc::GetReadMsg()
{
    for (int i = 0; i < MAX_RECVSTACK; i++)
    {
        if (m_RecvStack[i].used == 1)
        {
            m_RecvStack[i].used = 0;
            return m_RecvStack[i].buf;
        }
    }

    return NULL;
}
