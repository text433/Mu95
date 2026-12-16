#pragma once
// Winsock on BSD sockets. WSAAsyncSelect is emulated by the message pump (platform/src/win32_window.cpp),
// which polls the registered sockets and posts the window message with FD_READ / FD_WRITE / FD_CLOSE.
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>
typedef int SOCKET;
typedef struct hostent HOSTENT, *LPHOSTENT;
typedef struct sockaddr SOCKADDR, *LPSOCKADDR;
typedef struct sockaddr_in SOCKADDR_IN, *LPSOCKADDR_IN;
typedef struct in_addr IN_ADDR;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define closesocket close
#define ioctlsocket ioctl
#define WSAEWOULDBLOCK EWOULDBLOCK
#define WSAEINPROGRESS EINPROGRESS
#define WSAECONNRESET ECONNRESET
#define WSAENOTCONN ENOTCONN
#define WSADESCRIPTION_LEN 256
#define WSASYS_STATUS_LEN 128
typedef struct WSAData { WORD wVersion, wHighVersion; char szDescription[WSADESCRIPTION_LEN + 1]; char szSystemStatus[WSASYS_STATUS_LEN + 1]; unsigned short iMaxSockets, iMaxUdpDg; char* lpVendorInfo; } WSADATA, *LPWSADATA;
#define FD_READ 0x01
#define FD_WRITE 0x02
#define FD_OOB 0x04
#define FD_ACCEPT 0x08
#define FD_CONNECT 0x10
#define FD_CLOSE 0x20
#define WSAGETSELECTEVENT(l) LOWORD(l)
#define WSAGETSELECTERROR(l) HIWORD(l)
#define WSAMAKESELECTREPLY(e, err) MAKELONG(e, err)
WINEXTERN int WSAStartup(WORD ver, LPWSADATA data);
WINEXTERN int WSACleanup(void);
WINEXTERN int WSAGetLastError(void);
WINEXTERN int WSAAsyncSelect(SOCKET s, HWND h, UINT msg, LONG events);
