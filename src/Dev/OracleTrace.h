// OracleTrace.h - packet recorder of the oracle (ORACLE_TRACE, Dev.h). NOT from the binary: instrumentation.
//
// Writes OracleTrace.bin next to main.exe, so a session of this faithful port can be compared with the same
// session in the derived repository (SpdMu97x). Format, little endian:
//
//   header   "ORTR" + DWORD version (1)
//   record   DWORD tick   - milliseconds since the first record (timeGetTime)
//            BYTE  dir    - 0 = client -> server, 1 = server -> client
//            BYTE  flags  - bit 0: the packet travels encrypted (C3/C4) on the wire
//            WORD  len    - bytes that follow
//            BYTE  data[len]
//
// What is recorded is the packet in plain text: on the way out, the buffer that SendPacket hands to
// SimpleModulus (with the serial byte, without the random pad); on the way in, the buffer that
// ProtocolRecvDispatch hands to the switch (already decrypted and rebuilt as C1/C2). Packets sent without
// SimpleModulus are recorded as they go to send() (the chained XOR of some packets included).
#pragma once

#include <windows.h>

#define ORACLE_TRACE_FILE       "OracleTrace.bin"
#define ORACLE_TRACE_VERSION    1

#define ORACLE_DIR_SEND         0
#define ORACLE_DIR_RECV         1

#define ORACLE_FLAG_ENCRYPTED   0x01

void OracleTraceWrite(int iDir, int iFlags, const BYTE* pData, int iLen);
