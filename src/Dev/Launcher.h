// Launcher.h - open main.exe without the launcher/.bat (launcher.h of the DLL). NOT a port: user
// development switch of the faithful port, enabled by DEV_NO_LAUNCHER (Dev.h).
//
// The original only works launched with a command line ("main.exe connect /u<ip> /p<port>"). With no
// arguments WinMain relaunches mu.exe and exits (0x0041E163-0x0041E1B0); the DLL swaps the JNC at
// 0x0041E175 for JMP and writes the IP and port below into the globals before WinMain. Here:
//   - WinMain: the relaunch branch is left out by #ifdef;
//   - WinMain: LauncherInit() runs right before GetConnectServerInfo (0x0041E142), which only writes
//     szServerIpAddress / g_ServerPort if the command line brings /u and /p - in that case it
//     still applies, as in the original and in the DLL.
#pragma once

// Server compiled into the source. If the server address changes, recompile. Since 2026-11-19 it is the
// local ConnectServer (EMU\config.xml, port 44405) - the VPS of the DLL's launcher.h
// (108.165.230.184) is no longer used, at the user's request.
#define LAUNCHER_SERVER_IP      "127.0.0.1"
#define LAUNCHER_SERVER_PORT    44405

// "255.255.255.255" + terminator.
#define LAUNCHER_IP_MAX         16

// launcher.cpp: LauncherInit (only the LauncherSetServer part; the JNC->JMP became #ifdef in WinMain).
void LauncherInit(void);

