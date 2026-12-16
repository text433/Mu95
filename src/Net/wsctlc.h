// wsctlc.h - CWsctlc, the client socket. Module 0x0043CB00-0x0043D057 of the 0.97d binary.
//
// Single object: SocketClient @ 0x055C51F0 (0x7D5F5C bytes - almost 8 MB, because of the queue of
// 1000 received packets). No vtable. Layout checked by the accesses of the module functions:
//
//   +0x0000  m_hWnd
//   +0x0004  m_iMaxSockets
//   +0x0008  m_socket              (0x055C51F8)
//   +0x000C  m_SendBuf[0x2000]     (0x055C51FC)
//   +0x200C  m_nSendBufLen         (0x055C71FC)
//   +0x2010  m_RecvBuf[0x2000]     (0x055C7200)
//   +0x4010  m_nRecvBufLen         (0x055C9200)
//   +0x4014  m_LogPrint            (0x055C9204)
//   +0x4018  m_logfp               (the constructor zeroes; nobody else in the module reads - the
//                                   LogPrintOn/Off that used it became empty in this build)
//   +0x401C  m_RecvStack[1000]     (0x2008 bytes each: used, len, buf[0x2000])
//
// Names and structure: wsctlc.h from 5.2. Differences in 0.97d: there is no m_bGame nor CPacketQueue (the
// packet queue is a fixed vector inside the object), and there are no ShutdownConnection, Cleanup,
// the sSend with socket, LogHexPrint nor LogPrint. LogPrintOn and LogPrintOff exist, empty (their
// body in 5.2 is _DEBUG only): the linker merged them into the `ret` at 0x00403A20.
#pragma once

#include "Dev/Dev.h"
#ifdef ORACLE_TRACE
#include "Dev/OracleTrace.h"
#endif

#define MAX_SENDBUF     8192
#define MAX_RECVBUF     8192
#define MAX_RECVSTACK   1000    // GetReadMsg @ 0x0043D020 walks 1000 positions

typedef struct
{
    int used;
    int len;
    BYTE buf[MAX_RECVBUF];
} STRUCT_RECVSTACK;

C_ASSERT(sizeof(STRUCT_RECVSTACK) == 0x2008);

class CWsctlc
{
private:
    HWND    m_hWnd;
    int     m_iMaxSockets;
    SOCKET  m_socket;

    BYTE    m_SendBuf[MAX_SENDBUF];
    int     m_nSendBufLen;

    BYTE    m_RecvBuf[MAX_RECVBUF];
    int     m_nRecvBufLen;

    int     m_LogPrint;
    FILE*   m_logfp;        // name from 5.2: same position, right after m_LogPrint, zeroed together in the constructor

    STRUCT_RECVSTACK m_RecvStack[MAX_RECVSTACK];

public:
    CWsctlc(void);

    SOCKET GetSocket();
    BOOL Startup();
    int  Create(HWND hWnd);
    BOOL Close();
    int  Connect(char* ip_addr, unsigned short port, DWORD WinMsgNum);
    int  FDWriteSend();
    void LogHexPrintS(BYTE* buf, int size);
    void LogPrintOn();                          // empty: falls into the shared `ret` 0x00403A20
    int  nRecv();
    int  PushReadMsg(BYTE* buf, int size);      // own name (pair of GetReadMsg)
    BYTE* GetReadMsg();

    // Inlined at every send point (does not exist as a function in the binary).
    // Sends; if the socket returns WSAEWOULDBLOCK, stores what is left in m_SendBuf.
    __forceinline int sSend(char* buf, int len)
    {
        int nResult;

        int nLeft = len;
        int nDx = 0;
        if (m_socket == INVALID_SOCKET) return FALSE;

#ifdef ORACLE_TRACE
        // DEV (ORACLE_TRACE): records the packet as it goes to send(); the encrypted ones (C3/C4) were
        // already recorded in plain text by SendPacket.
        if ((BYTE)buf[0] != 0xC3 && (BYTE)buf[0] != 0xC4)
        {
            OracleTraceWrite(ORACLE_DIR_SEND, 0, (BYTE*)buf, len);
        }
#endif

        while (1)
        {
            nResult = send(m_socket, (char*)buf + nDx, len - nDx, 0);
            if (nResult == SOCKET_ERROR)
            {
                if (WSAGetLastError() != WSAEWOULDBLOCK)
                {
                    Close();
                    return FALSE;
                }
                else
                {
                    if ((m_nSendBufLen + len) > MAX_SENDBUF)
                    {
                        Close();
                        return FALSE;
                    }
                    memcpy(m_SendBuf + m_nSendBufLen, buf, nLeft);
                    m_nSendBufLen += nLeft;
                    return FALSE;
                }
            }
            else
            {
                if (nResult == 0)
                {
                    break;
                }
                if (m_LogPrint)
                {
                    LogHexPrintS((BYTE*)buf, nResult);
                }
            }
            nDx += nResult;
            nLeft -= nResult;
            if (nLeft <= 0) break;
        }
        return TRUE;
    }
};

C_ASSERT(sizeof(CWsctlc) == 0x7D5F5C);

extern CWsctlc SocketClient;        // 0x055C51F0

// 0x05D9B360 - zeroed when the socket is created and when it is closed; read in SendCheck
// (0x0042156E) and in WndProc. Still unnamed.
extern int DAT_05D9B360;
