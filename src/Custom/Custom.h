// Custom.h - switches of the customs. NOT from the binary.
//
// The faithful port is frozen in the tag fiel-97d. Customs enter here, few and on request of the user
// (decision of 2026-11-30). At each point of a ported function: `#ifdef CUSTOM_... / #else <the
// original> / #endif`, with the comment `CUSTOM (CUSTOM_...)` giving the address in the binary. The
// original path is never removed: with every switch off, the build is the faithful port.
#pragma once

// Texture range of the items above the original table - what SpiderMu's Tex.dll does.
//
// The item models and textures of the SpiderMu Data use more textures than the 0.97d range holds: they
// go past index 0x2BC and are reopened by OpenSkills (0x2BC) and by the map load (0x2EE), so wings,
// books and potions are drawn with skill or terrain textures. The original main.exe only works with this
// Data because Tex.dll moves the range. Brought from SpdMu97x (SPD_TEX_RANGE).
//   - the Bitmaps table gains CUSTOM_TEX_EXTRA (0x200) entries after the 0x5AA original ones;
//   - OpenItemTextures (0x00503BF0, called from 0x0050BCE0): the next free index (TextureIndex,
//     0x088A3428) becomes 0x5AA before the body; the game's release loops (up to MAX_BITMAPS) never
//     reach there, so nobody reopens those textures;
//   - FindTextureByName (0x00500BC0): a second search over the extra entries, so the models loaded
//     afterwards (skills, map) still reuse the item textures with the same name.
#define CUSTOM_TEX_RANGE
#define CUSTOM_TEX_EXTRA        0x200

// Minimizing in window mode (DEV_WINDOW_MODE). The original closes itself when minimized or inactive; window
// mode swallows that close, and what the original did on the way to it is left behind. Three fixes, brought
// from SpdMu97x (FIX_MINIMIZED_LOADING_WORLD, FIX_MINIMIZED_KILL_GL, FIX_INACTIVE_WINDOW_GRAB):
//
//   CUSTOM_FIX_MINIMIZED_LOADING_WORLD - black or frozen screen after minimizing.
//   - WinMain loop (0x00420834): each idle pass adds 1 to g_iNoMouseTime, reset only while the window is
//     not minimized. Minimized, nothing is drawn and the loop spins thousands of times per second: in well
//     under a second it reaches the branch that warns the server (SendHackingChecked(1), once), turns on
//     WINDOWMINIMIZED_TIMER and writes LoadingWorld = 0x7452FD (7.6 million). In the original the timer then
//     closed the client; in window mode the client survives with LoadingWorld poisoned: RenderMainScene
//     returns without drawing and the interface ignores input while LoadingWorld > 30, and it only goes
//     down by 1 per frame - days.
//   - the fix only skips the LoadingWorld write; the server warning and the timer stay as in the original.
//
//   CUSTOM_FIX_MINIMIZED_KILL_GL - black or frozen screen after minimizing, part 2.
//   - while inactive, the WinMain loop calls SetForegroundWindow / SetFocus on every pass; with the window
//     minimized this ACTIVATES it without restoring it (g_bWndActive = true). Active and minimized, the loop
//     no longer resets g_iNoMouseTime and SceneDispatch runs: at its end, g_iNoMouseTime > 31 sends
//     SendHackingChecked(2) and calls KillGLWindowEx (0x005237B5), which destroys the OpenGL context and
//     the text DC. The original closed the client right after; window mode keeps it open, without a context.
//   - the fix skips that test while the window is minimized. Restored it never fires anyway (the loop
//     resets the counter first), so nothing else changes.
//
//   CUSTOM_FIX_INACTIVE_WINDOW_GRAB - the window comes back by itself the first two times it is minimized.
//   - WinMain loop, inactive branch: on every pass the original calls SetForegroundWindow + SetFocus
//     (0x00420FE6 / 0x00420FF3), and the first two times it minimizes and maximizes the window (0x0042142A /
//     0x00421516; in window mode: SW_SHOWNA + SW_RESTORE). In fullscreen this pulled the game back to the
//     front; in window mode it restores the window the player just minimized, tries to steal the focus
//     from the program the player switched to, and would undo the tray (CUSTOM_TRAY_MODE).
//   - the fix drops those window calls; the inactivity counter, the flag and the timer stay.
#define CUSTOM_FIX_MINIMIZED_LOADING_WORLD
#define CUSTOM_FIX_MINIMIZED_KILL_GL
#define CUSTOM_FIX_INACTIVE_WINDOW_GRAB

// Tray mode, modelled on the Kayito client's TrayMode - src/Custom/TrayMode.cpp. Brought from SpdMu97x
// (SPD_TRAY_MODE).
//   - WndProcWz, 0x00414190 (start): F12 with the window focused hides it and adds the tray icon (balloon
//     "I'm Here"); a left click on the icon shows it again. Kayito sees the F12 through a global keyboard
//     hook; here it is the window's own WM_KEYDOWN.
//   - needs CUSTOM_FIX_INACTIVE_WINDOW_GRAB: without it the inactive branch of the WinMain loop pulls the
//     hidden window back.
//   - needs DEV_WINDOW_MODE (src/Dev/Dev.h): without it the original closes the client when the window goes
//     inactive / hidden, so hiding to the tray would close the game. Checked by #error below.
#ifndef MU_SDL
#define CUSTOM_TRAY_MODE
#endif

// Attack / spell that never lands with high agility.
//   - AttackStage (0x00447AD0, default case): the strike of a normal attack or spell (the effect, and with
//     it the damage packets) fires when the action reaches AnimationFrame >= 5; otherwise only when AttackTime
//     counts 15 ticks (600 ms). SetAttackSpeed (0x00443000) has no cap: with high Dexterity (32767 ->
//     MagicSpeed 2184 on the wizard) the action advances ~4.6 frames per 40 ms tick, goes from below 5 straight
//     past its end and the hero is back to idle before AttackStage sees frame 5. Holding the button, each new
//     cast resets AttackTime to 1, so nothing comes out until the button is released. Original behavior.
//   - the fix, in MoveCharacter (0x00448940) where the ended action goes to SetPlayerStop: if an attack / spell action
//     (0x22..0x5B) ended with the strike still pending, AttackTime goes to 15 and the strike fires on that
//     tick. Only for the skills of the default case of AttackStage (all but 0x2B, 0x2F, 0x30, 0x31, 0x34 and
//     0x37, which have their own case and time their own effects; 0x2C..0x2E, 0x32, 0x33, 0x35 and 0x36 have
//     no case and DO go through the default). The animation keeps the real speed.
//   - at that speed the client sends one C1 1E every ~80 ms: the GS 0.96.40 only accepts it with
//     IsIgnorePacketHackDetect = 0 and IsKickDetecHackCountLimit = 0 in commonserver.cfg (its floor is 200 ms).
#define CUSTOM_FIX_ATTACK_FRAME_SKIP

// Leaving the game leaves the system changed.
//   - WinMain, before the message loop: turns on SPI_SCREENSAVERRUNNING, sets the screen saver time to 5 hours and
//     registers Alt+Tab as a hotkey of the window. DestroyWindow (0x00413D80), which undoes the screen
//     saver, has no caller in the binary (five NOPs at 0x0042153C where 5.2 calls it), and nobody calls
//     UnregisterHotKey: after the game closes, the screen saver stays at 5 hours until logoff.
//   - the fix calls DestroyWindow() after the message loop (as 5.2 does, inside a try: the release
//     loops run after KillGLWindowEx) and UnregisterHotKey before it.
#define CUSTOM_FIX_EXIT_CLEANUP

// 100% of a CPU core with the game in the background.
//   - WinMain message loop: with no message, the loop runs again at once. With the window inactive,
//     minimized or in the tray (CUSTOM_TRAY_MODE) nothing is drawn, so it only spins.
//   - the fix waits up to 10 ms for a message (MsgWaitForMultipleObjects; the socket arrives as a window
//     message, so it still wakes at once) when the window is inactive or minimized. Side effect: the
//     minimized counter (g_iNoMouseTime) reaches the server warning in ~10 s instead of a fraction of a second.
#define CUSTOM_FIX_IDLE_CPU

// Login with a long account overruns the stack.
//   - SendRequestLogIn (embedded in LoginScene, 0x0051B06A..): strcpy of the account (InputTextMax[0] up to
//     30 / 42) into a 12-byte stack buffer and into LogInID[28]; password over 11 characters tramples the
//     account already copied.
//   - the fix copies with a limit: the packet only carries MAX_ID_SIZE / MAX_PASSWORD_SIZE bytes anyway.
#define CUSTOM_FIX_LOGIN_OVERFLOW

// The game closes silently when started from another working folder.
//   - OpenMainExe (0x00412490, called by WinMain at 0x0041E1DE): opens the executable by the file name
//     taken from the command line, relative to the current folder; with another current folder CreateFile
//     fails and WinMain returns. The name is also copied without a limit into MAX_PATH.
//   - the fix opens the path from GetModuleFileName and logs the failure.
#define CUSTOM_FIX_MAINEXE_PATH

// Music without MuPlayer.exe.
//   - PlayMp3 (0x00412050) runs "MuPlayer.exe <file>" and returns at once when MuPlayer.exe is missing - and
//     it did not come with this package, so no MP3 plays (Data\Music has them).
//   - the fix: with MuPlayer.exe missing, the track plays through the Windows MCI player (mciSendString,
//     "mpegvideo", on a loop); StopMp3 and DestroyWindow close it. If MuPlayer.exe is there, it is used as in
//     the original. The music option still starts off (registry MusicOnOff), as in the original.
#define CUSTOM_MUSIC_MCI

// Release of the object cloths (o->m_pCloth) without undefined behavior.
//   - RenderCharacter / CreateCharacter create o->m_pCloth with new CPhysicsCloth[1] or new CPhysicsClothMesh[1],
//     and DeleteCloth (0x004488A0) releases it with delete[] through a CPhysicsCloth*. For the CPhysicsClothMesh
//     array that is undefined behavior in standard C++; MSVC works because of the vector deleting destructor.
//   - the fix: every o->m_pCloth is created with a scalar new (there is always exactly one) and released with
//     a scalar delete through the virtual destructor. No change in behavior.
#define CUSTOM_FIX_CLOTH_DELETE

// The game keeps running in the background. Brought from SpdMu97x (SPD_BACKGROUND_RUN).
//   - WinMain loop (the `if (g_bWndActive) SceneDispatch` after the idle counters, JE at 0x00420FCA over the
//     CALL at 0x00420FD2): the original only runs the frame - movement, attacks, skills, monsters and
//     drawing - with the window active, so a character left leveling froze as soon as the player switched
//     to another program, minimized or sent the game to the tray. Here SceneDispatch also runs while
//     inactive; the rest of the inactive branch is unchanged.
//   - input stays blocked: WndProcWz ignores mouse and keyboard messages while inactive, and the keys read
//     with GetAsyncKeyState come back "up" out of focus (CUSTOM_KEY_FOCUS, which this switch requires).
//   - needs CUSTOM_FIX_MINIMIZED_KILL_GL: with the frame running minimized, the original's idle-mouse test
//     at the end of SceneDispatch would destroy the OpenGL context.
#define CUSTOM_BACKGROUND_RUN

// Keyboard only with the game in the foreground - src/Custom/KeyFocus.cpp. What SpiderMu's Version.dll does
// by swapping the IAT slot 0x0054D368 (user32!GetAsyncKeyState); brought from SpdMu97x (SPD_KEY_FOCUS).
//   - the game keys do not arrive by message: the client reads the PHYSICAL keyboard with GetAsyncKeyState,
//     with or without focus. With the frame running in the background (CUSTOM_BACKGROUND_RUN) it would obey
//     what the player types in another program.
//   - every GetAsyncKeyState of the ported functions goes through KeyFocusGetAsyncKeyState, which returns 0
//     ("key released") if the game window is not the foreground one or is minimized. As the DLL swaps one
//     slot for all callers, here it is one macro for all callers (KeyFocus.h, included by stdafx.h), instead
//     of an #ifdef at each of the 54 calls.
#define CUSTOM_KEY_FOCUS

// Another character attacking very fast is seen standing still.
//   - the attack / cast packets of another character (C1 18 actions 0x64 / 0x65, ReceiveAction 0x0042AB00;
//     C3 1E, ReceiveMagicContinue 0x0042C320) restart its animation at frame 0 with AttackTime = 1. The
//     animation runs at the speed of the LOCAL hero (SetAttackSpeed writes Models[MODEL_PLAYER].Actions[]),
//     so when the attacker has much more agility than who watches, a new packet arrives (every ~80 ms)
//     before the animation reaches the strike frame: it restarts forever, the sword never turns and the
//     skill effect never comes out. Original behavior.
//   - the fix: while the previous attack / the same skill of that character has not struck yet
//     (0 < AttackTime < 15, attack action 0x22..0x5B still playing), the new packet does not restart the
//     animation. It plays to the end at the watcher's speed, strikes, and the next packet starts the next.
//     With CUSTOM_FIX_ATTACK_FRAME_SKIP the strike also fires when the action ends first. Never the hero.
//   - and the pace: the interval between the attack packets of that character (smoothed, side table by
//     index) is how long one of its attacks really takes; CharacterAnimation (0x004477A0) plays its attack
//     action fast enough to fit in that interval (never slower than the original speed), so the watcher
//     sees the attacker's rhythm and not its own. A single attack (no packet in the last 1.5 s) is untouched.
#define CUSTOM_FIX_REMOTE_ATTACK_RESTART

// Packets from the server trusted blindly (audit C1..C13, 2026-12-03). SECURITY FIX (2026-12-03).
//   - the original handlers take counts, slots and indexes from the packet and never compare them with the
//     packet size nor with the size of the target array: a fake server, or anyone who intercepts the
//     connection (the protocol has no real encryption), writes over global memory and the stack - server
//     list (F4 02), party (0x42), guild (0x52), Devil Square rank (0x93), item slots (0x22, 0x24, 0x31,
//     0x32, 0x39, F3 10, F3 14...), quest (A0..A2), notices (0x0D), F1 03 / F1 04, F3 11 / 0x29, F3 40,
//     summon name (0x1F); the viewport loops read past the packet; the recv framing (wsctlc.cpp) hangs on
//     size 0.
//   - the fix: ProtocolRecvDispatch keeps the packet size in g_iRecvPacketSize and copies the packet into a
//     zeroed buffer before dispatching (reads past the end see zeros, never stale data); each handler caps
//     its count by the size and by the array, and drops slots / indexes outside the array. A legitimate
//     server never sends those values, so nothing changes in normal play.
#define CUSTOM_FIX_RECV_BOUNDS

// Settings.ini without a range for Width / Height (audit C14). SECURITY FIX (2026-12-03).
//   - huge values make the screenshot buffer (ZzzOpenglUtil.cpp) overflow its size computation.
//   - the fix clamps the resolution read from Settings.ini to 320x240 .. 7680x4320.
#define CUSTOM_FIX_SETTINGS_RANGE

// Item models larger than their inventory cells (2026-12-03, reported in game: Gladius).
//   - RenderItem3D draws every weapon with one fixed scale (0.0025) made for the original 0.97d models; the
//     distribution's models (custom swords, maces...) are bigger and are drawn over the neighbor cells, even
//     though the item takes only its Width x Height cells (same size in Item.bmd and on the server).
//   - the fix: RenderItemInBox passes its box to RenderItem3D, which projects the model's vertices on the
//     screen; if the drawing leaves the box by more than a margin, the scale is reduced and the drawing is
//     centered in the box. Models that already fit (all the original ones) are drawn exactly as before.
#define CUSTOM_FIX_ITEM_BOX_FIT
