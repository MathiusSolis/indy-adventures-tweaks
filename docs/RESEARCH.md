# Reverse-engineering notes

All addresses are for the **Steam** `LEGOIndy2.exe` (PE time stamp `0x4AE18965`, image base `0x400000`, fixed, so
addresses in the disassembler equal addresses in the running process). There are no symbols: names such as
`FUN_00656f00` are automatic names, and every meaning below was inferred from code and from live experiments. Treat
them as working hypotheses. The code is in `src/indyadventurestweaks.c`.

Work was done on Linux (CachyOS, Proton, DXVK) with the game running, and every change was checked in game by a
human player.

## 1. Getting the code

The exe is SteamStub-encrypted (`.bind` section). `tools/dump_text.py PID EXE OUT` copies the decrypted
`.text`/`.rdata`/`.data` of the running game into a copy of the exe for the disassembler.

## 2. Frame rate

PCGamingWiki: the game has no frame rate cap, but above 100 fps the jump fails in some places, and the full-screen
mode often gets a 60 Hz refresh rate. The player's `pcconfig.txt`
(`%APPDATA%\LucasArts\LEGO® Indiana Jones™ 2\pcconfig.txt`) had `ScreenWidth 3840`, `ScreenHeight 1080`,
`ScreenRefreshRate 60`, `VerticalSync 1`.

Under DXVK a 60 Hz full-screen request on a 120 Hz screen is imitated with a frame limiter, so the game ran at 60.
The mod hooks, through their vtables (shared by every object of the class):
- `IDirect3D9::CreateDevice` (index 16) and `IDirect3DDevice9::Reset` (16): in full screen, `FullScreen_RefreshRateInHz`
  is set to 0 (the screen's current rate). If `CreateDevice` refuses, it is called again with the game's values.
- `IDirect3DDevice9::Present` (17): a frame limiter (`FrameRateLimit`): sleep until 1 ms before the deadline, then
  spin; the deadline advances by one period, and restarts after a stall.

The vtables are reached from a `Direct3DCreate9` object the mod creates on its own thread at start-up, before the game
creates its device (DXVK shares one vtable per class).

## 3. Hitches when changing areas

Recorded in the hub at 120 fps with `tools/stutter/record.sh` (perf of all threads + the main thread's Windows stack
whenever it is blocked, read from `/proc/PID/mem`) while the player crossed between areas that hitched.

The main thread often slept ~25 ms in a `Sleep` call from `0x656FC6`, inside `FUN_00656f00`:

```
FUN_00656f00 (called once per frame from 0x710A55):
  if [0xFD7870] == 0 and loader queue [0xFD7864] is empty (+0x20 == +0x24): return 0
  t = time since the frame started (FUN_00617510, base at [0x104980C]/[0x1049810])
  ms = max(1, (1/60 - t) * 1000)     ; constants 1/60 at 0xC764A8, 1000 at 0xC859E8, 1.0 at 0xC75A68
  Sleep(ms); return 0
```

So while a load runs or is queued, the main thread waits until 1/60 s has passed since the frame started: the frame
rate falls to 60 fps during every area load. At 60 fps nothing is visible. The same idea as LEGO Pirates of the
Caribbean's frame limiter (which switches its target to 60 fps while the loader is busy) and The Complete Saga's 20 ms
sleep while loading.

**Fix:** `0x656F00` `sub esp,0x10` (`83 ec 10`) -> `xor eax,eax; ret` (`31 c0 c3`). The caller ignores the result and
cleans the stack (`add esp,4`). Tested live first (written to `/proc/PID/mem`), then in the mod: no hitches in the hub
at 120 fps. The loader runs on its own thread, so it does not need the main thread to wait.

The mod finds the function by its code instead of the fixed address, so other builds (GOG) work if the code is the
same. It scans the exe's `.text` for

```
83 EC 10  83 3D ?? ?? ?? ?? 00  75 ??  A1 ?? ?? ?? ??  8B 48 24  8B 15 ?? ?? ?? ??  8B 42 20  3B C1  0F 84
```

(absolute addresses and the jump distance left out), then checks the body: within 0x100 bytes an
`fsubr qword [x]` whose constant is 1/60, and the tail `FF 15 ?? ?? ?? ?? 33 C0 83 C4 10 C3`
(`call [Sleep]; xor eax,eax; add esp,0x10; ret`). It patches only if exactly one match is found. In the Steam exe
the only match is `0x656F00`. The scan is repeated every 100 ms for up to 60 s, until SteamStub has decrypted the
code.

## 4. Open: the jump above 100 fps

Not investigated yet. To find it: the jump code reads the frame time; compare the jump height at 60 and 120 fps and
look for a per-frame constant (gravity or jump impulse not scaled by the frame time).

## 5. Tools

| File | Purpose |
|---|---|
| `tools/dump_text.py PID EXE OUT` | Copy the decrypted sections of the running game into an exe copy. |
| `tools/stutter/record.sh [secs]` | perf + main-thread PE stacks while the game runs (no gdb). |
| `tools/stutter/blocks.py rec.log` | Longest main-thread blocks in a recording. |

Never commit game executables or dumps.
