// Launcher.cpp - open main.exe without the launcher/.bat (launcher.cpp of the DLL). NOT a port: see
// Launcher.h. Compiles empty without DEV_NO_LAUNCHER.
//
// Functions:
//   LauncherInit  <- LauncherInit / LauncherSetServer of the DLL. Called by WinMain right before
//                    0x0041E142 (GetConnectServerInfo). The DLL's LauncherKillRelaunch (0x0041E175,
//                    JNC -> JMP) is the #ifdef DEV_NO_LAUNCHER in WinMain.
//
// Binary globals it touches: szServerIpAddress 0x0055C538 (char*), g_ServerPort 0x0055C53C.

#include "stdafx.h"
#include "Dev/Dev.h"

#ifdef DEV_NO_LAUNCHER

#include "Utilities/Log/ErrorReport.h"
#include "Dev/Launcher.h"

// szServerIpAddress is a POINTER to the string: the buffer must live as long as the process lives.
// Copy into its own buffer, like the DLL, because it is not known whether anyone writes through the pointer.
static char g_szLauncherServerIp[LAUNCHER_IP_MAX] = { 0 };

// <- LauncherInit / LauncherSetServer (launcher.cpp). Writes the compiled IP and port into the globals
// that GetConnectServerInfo overwrites when the command line brings /u and /p.
void LauncherInit(void)
{
    lstrcpynA(g_szLauncherServerIp, LAUNCHER_SERVER_IP, LAUNCHER_IP_MAX);
#ifdef MU_SDL
    // MU_SDL: on a phone the server is another machine, so [Server] IP / Port of Settings.ini override
    // the compiled-in address.
    GetPrivateProfileStringA("Server", "IP", LAUNCHER_SERVER_IP, g_szLauncherServerIp, LAUNCHER_IP_MAX, DEV_SETTINGS_INI);
    int iPort = (int)GetPrivateProfileIntA("Server", "Port", LAUNCHER_SERVER_PORT, DEV_SETTINGS_INI);
#endif

    BOOL bServerSet = FALSE;

    if (g_szLauncherServerIp[0] != 0)
    {
        szServerIpAddress = g_szLauncherServerIp;
#ifdef MU_SDL
        g_ServerPort = (WORD)iPort;
#else
        g_ServerPort = (WORD)LAUNCHER_SERVER_PORT;
#endif
        bServerSet = TRUE;
    }

    g_ErrorReport.Write("> [DEV_NO_LAUNCHER] server %s:%d %s.\r\n",
        g_szLauncherServerIp, (int)g_ServerPort, (bServerSet ? "applied" : "NOT applied"));
}


#endif // DEV_NO_LAUNCHER
