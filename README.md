# MU 0.97d for Android

Port of the MU Online 0.97d client (`main.exe` 0.97.2) to Android, on SDL2.

The game code in `src/` is the C++ client of [GDAcode/MU-0.97d-Full](https://github.com/GDAcode/MU-0.97d-Full)
(MIT License, see `LICENSE`), almost unchanged. Windows is replaced underneath it by a small Win32 layer
on SDL2 (`platform/`), so the game keeps its own `WinMain`, `WndProc` and message loop.

| Path | What it is |
| :--- | :--- |
| `src/` | Game client (from MU-0.97d-Full `Source/Client/Main/src`). Changes are marked `MU_SDL`. |
| `platform/include/windows.h` | Win32 types, constants and declarations the client uses. |
| `platform/src/win32_window.cpp` | Window, message queue, mouse / keyboard / touch, timers, WGL, `WSAAsyncSelect`. |
| `platform/src/win32_core.cpp` | Files (Windows paths, case-insensitive names), ini, registry (in `registry.ini`), time. |
| `platform/src/win32_gdi.cpp` | Text rasterization (GDI `TextOut` into the 24-bit DIB) with stb_truetype. |
| `platform/src/sound_sdl.cpp` | DirectSound effects and MCI mp3 music on SDL audio (dr_mp3). |
| `third_party/` | libjpeg 6b, stb_truetype, dr_mp3. |

## Build (Linux desktop, for testing)

The client expects the 32-bit Win32 ABI (struct sizes are checked with `C_ASSERT`), so the desktop build is
32-bit: `clang`, `gcc-multilib`, `libsdl2-dev` (headers) and `libsdl2-2.0-0:i386 libgl1:i386` (libraries).

```
cmake -S . -B build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build -j
MU_DATA=/path/to/Client ./build/mu097d
```

`MU_DATA` is the client folder (with `Data/`, `Settings.ini` and `main.exe`, which the client opens to
compute its checksum).

## Touch controls

- One finger: left mouse button (move, attack, click on the interface).
- Second finger while the first is down: right mouse button (skills).
- Android back button: Esc.

## Status

- [x] Client compiles and links against the Win32 layer (Linux, 32-bit).
- [x] Runs on Linux up to the login screen (3D scene, interface, text).
- [ ] Android project (SDL2 + gl4es, armeabi-v7a) and APK.
- [ ] Test against the server.
