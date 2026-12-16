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
- Three-finger tap: show / hide the on-screen keyboard (login, chat).
- Android back button: Esc.

## Status

- [x] Client compiles and links against the Win32 layer (Linux, 32-bit).
- [x] Runs on Linux up to the login screen (3D scene, interface, text).
- [x] Android project (SDL2 + gl4es, armeabi-v7a), APK built by GitHub Actions (Releases).
- [ ] Test against the server.

## Android

The APK is built by GitHub Actions (`.github/workflows/android.yml`) on every push and attached to a release
(`build-N`). To play:

1. Copy the client folder (`Data/`, `Settings.ini`, `main.exe`) to the phone, into a folder named `MU95`
   at the top of the internal storage (`/storage/emulated/0/MU95`).
2. In `MU95/Settings.ini` set the server address (the PC that runs MuServer, on the same Wi-Fi):
   ```
   [Server]
   IP=192.168.1.50
   Port=44405
   ```
3. Install the APK and open it. The first time it asks for "All files access" (to read `MU95`): allow it and
   open the game again.

Rebuilding `main.exe` changes its checksum: the phone reads `MU95/main.exe`, so it must be the same file the
server's `CheckSum.dat` was made for (the one shipped in `Client/`).

## Pārlūka versija (WebAssembly)

Tā pati spēle, nokompilēta ar Emscripten (`emcmake cmake -S . -B build-web && cmake --build build-web`).
GitHub Actions katru push publicē `MU95-web-N.zip` (Releases → `web-N`): `site/` ar `mu97d.html/js/wasm`,
Docker faili un `make_web_data.sh`.

Viss uz viena Linux servera (Ubuntu, CentOS ...) ar Docker: SQL Server, 0.97d serveris (GDAcode MuServer
zem Wine, datubāzei FreeTDS), ConnectServer (`docker/connectserver.py`), web klients un WebSocket tilts.

```
unzip MU95-web-N.zip && cd MU95-web
git clone --depth 1 https://github.com/GDAcode/MU-0.97d-Full.git /root/MU-0.97d-Full
sh make_web_data.sh /root/MU-0.97d-Full/Client site
cp .env.example .env && nano .env                # paroles, PUBLIC_IP, MU_SERVER_DIR
docker compose up -d --build
```

Pārlūkā `http://<servera-ip>:9090`, konts `test` / `test` (nomaini!). Telefona APK: Settings.ini `[Server] IP=<servera-ip>`,
`Port=44405`. Ugunsmūrī jāatver 9090, 44405 un 55901.

Kāpēc tā: EMU ConnectServer.exe zem Wine sabojā savienojumus (IOCP), tāpēc to aizstāj Python versija;
Wine iebūvētā zlib1.dll lauž libxml2 (config.xml), tāpēc DataServer/JoinServer lieto savu zlib1.dll.
