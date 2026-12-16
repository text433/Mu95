// OracleTrace.cpp - packet recorder of the oracle (ORACLE_TRACE, Dev.h). NOT from the binary: see
// OracleTrace.h for the format. Compiles empty without ORACLE_TRACE.

#include "stdafx.h"
#include "Dev/Dev.h"

#ifdef ORACLE_TRACE

#include <stdio.h>
#include <mmsystem.h>
#include "Dev/OracleTrace.h"

static FILE* g_fpOracle = NULL;
static DWORD g_dwOracleStart = 0;
static BOOL  g_bOracleFailed = FALSE;

static BOOL OracleTraceOpen(void)
{
    if (g_fpOracle != NULL)
    {
        return TRUE;
    }
    if (g_bOracleFailed)
    {
        return FALSE;
    }

    g_fpOracle = fopen(ORACLE_TRACE_FILE, "wb");
    if (g_fpOracle == NULL)
    {
        g_bOracleFailed = TRUE;
        return FALSE;
    }

    DWORD dwVersion = ORACLE_TRACE_VERSION;
    fwrite("ORTR", 1, 4, g_fpOracle);
    fwrite(&dwVersion, sizeof(DWORD), 1, g_fpOracle);
    g_dwOracleStart = timeGetTime();
    return TRUE;
}

void OracleTraceWrite(int iDir, int iFlags, const BYTE* pData, int iLen)
{
    if (iLen < 0 || iLen > 0xFFFF || OracleTraceOpen() == FALSE)
    {
        return;
    }

    DWORD dwTick = timeGetTime() - g_dwOracleStart;
    BYTE byDir = (BYTE)iDir;
    BYTE byFlags = (BYTE)iFlags;
    WORD wLen = (WORD)iLen;

    fwrite(&dwTick, sizeof(DWORD), 1, g_fpOracle);
    fwrite(&byDir, 1, 1, g_fpOracle);
    fwrite(&byFlags, 1, 1, g_fpOracle);
    fwrite(&wLen, sizeof(WORD), 1, g_fpOracle);
    fwrite(pData, 1, iLen, g_fpOracle);

    // Flushed per record: a crash must not lose the end of the session, which is what gets compared.
    fflush(g_fpOracle);
}

#endif // ORACLE_TRACE
