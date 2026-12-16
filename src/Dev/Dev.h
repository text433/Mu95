// Dev.h - development switches of the faithful port. NOT from the binary.
//
// This repository is the faithful port of main.exe 0.97d: no SpiderMu customization, no fix of original
// bugs, no FPS or render work (all of that lives in the derived repository, SpdMu97x). The only exceptions
// are the two below, kept so the port can be run and tested at all (user decision, 2026-11-25: the original
// launcher no longer exists, and testing in full screen is not viable):
//
//   DEV_WINDOW_MODE - window / borderless / full screen from Settings.ini (src/Dev/WinMode.cpp, taken from
//                     the winmode.cpp of the SpiderMu Version.dll).
//   DEV_NO_LAUNCHER - opens without the launcher/.bat, with the server compiled in (src/Dev/Launcher.cpp).
//
// At each point of a ported function: `#ifdef DEV_... / #else <the original> / #endif`, with the comment
// `DEV (DEV_...)` giving the address in the binary. The original path is never removed: with both off the
// build is the original's behavior, launcher and full screen included.
//
// ORACLE_TRACE (off by default) - instrumentation, not behavior: records every packet sent and received, in
// plain text, to OracleTrace.bin (src/Dev/OracleTrace.cpp). It is how the derived repository is compared
// against this port. It does not change the game logic.
#pragma once

#define DEV_WINDOW_MODE
#define DEV_NO_LAUNCHER

// #define ORACLE_TRACE

// Settings.ini read by DEV_WINDOW_MODE.
#define DEV_SETTINGS_INI        ".\\Settings.ini"
