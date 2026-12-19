# indy-adventures-tweaks

> **Made with AI.** All the technical work in this repository was done by Claude, Anthropic's AI assistant: the
> reverse engineering, the code and the documentation. We worked on the live game together: I tested every step and
> decided how it had to turn out, and the result is what I was after. I did not review the code in detail; I am a
> programmer, but not a specialist in low-level/x86 or game modding. That is why I left everything needed to check,
> rebuild or improve the work here, in case someone with that experience wants to review it or take it further. See
> [docs/RESEARCH.md](docs/RESEARCH.md).

**English** · [Español](README.es.md)

**indy-adventures-tweaks** is a mod for **LEGO Indiana Jones 2: The Adventure Continues** (PC, Steam version,
`LEGOIndy2.exe`). For now it removes the **hitches when you move from one area to another** while playing above
60 fps, and lets you play above the 60 Hz the game tends to get stuck on.

This is where the mod starts: more improvements will follow, such as a fix for wide screens.

## What it fixes

### Stuttering

> [!NOTE]
> **The hitches have nothing to do with the frame rate itself**, but with how the game works inside: it waits on
> purpose while something loads. That is what the mod fixes. In this game the drop is to 60 fps, so if you play at 60
> you do not notice it; above that it happens at any rate, be it 75, 200 or 400, and the higher the rate, the more you
> notice it.
>
> Tested between 60 and 120 fps. This fix has no limit of its own, but the game does: above 100 fps some jumps fail
> (see [Known issues](#known-issues)).

#### Hitches when changing areas

While you play, the game loads the area you are heading for in the background, so there is no loading screen when
you walk in. In the hub, for example, that happens every time you go from one part to another.

The problem is one of the game's own rules: **while something is loading, the game does not go above 60 fps**. On
every frame it waits for whatever is left of 1/60 of a second, to leave CPU time to the loader. That made sense for
2009 processors; today, if you play above 60 fps, every load drops the game to 60 and back up again, and you feel it
as a hitch. The higher your frame rate, the more you notice it. At 60 fps you do not notice, because you were at 60
already.

indy-adventures-tweaks removes that wait. Loading works just the same, on its own thread; the game simply no longer
slows down meanwhile.

Tested in the hub at 120 fps, crossing back and forth between areas that used to hitch: no hitches.

### Frame rates above 60

The game has no frame rate cap of its own: with vsync it runs at the screen's refresh rate. But in full screen it
often gets stuck at 60 Hz, even when your screen is faster. indy-adventures-tweaks:
- in full screen, uses the screen's real refresh rate instead of 60 Hz (`UnlockRefreshRate`);
- caps the frame rate at the value you choose (`FrameRateLimit`).

## Known issues

- **Above 100 fps some jumps fail** (according to PCGamingWiki, the jump depends on the frame rate): some obstacles
  cannot be cleared. Until this is fixed, if you get stuck at a jump, lower `FrameRateLimit` to 100 or less.
- With vsync, a cap that does not divide the screen's refresh rate evenly (for example 100 fps on a 120 Hz screen) is
  not quite even: some frames stay up for one refresh and others for two. On a 120 Hz screen, the values that fit are
  120, 60 and 40.

## Coming later

- Fix the jump so the game can be played above 100 fps.
- A fix for wide screens (16:9 up to 32:9): on very wide screens the HUD and menus break.
- A **camera field-of-view (FOV)** setting. On very wide screens the game can feel zoomed in; the FOV setting
  pulls the camera back a little so you see more around you.

## Store versions

The goal is for it to work with both the **Steam** and the **GOG** versions. For now it has only been tested with the
Steam one. The GOG version usually ships the same game without Steam's protection, but its executable is not
necessarily identical, so that is still to be checked.

So that this is not a problem, the mod **does not use fixed positions in the executable**: at start-up it looks for
the code it has to fix by its shape (its byte "fingerprint") and patches it wherever it is. The frame rate fixes hook
Direct3D by name, so they do not depend on the version. If a fingerprint is not found, that fix is not applied and
the log says so; the rest keeps working.

For any other version, the code is open: the addresses and how each one was found are in
[docs/RESEARCH.md](docs/RESEARCH.md), so it can be adapted, by hand or with the help of an AI.

## Installation

There are no releases to download yet, so for now you have to build it from source (see
[Building from source](#building-from-source)). Ready-to-use releases are planned.

Requirements:
- The **Steam** version of LEGO Indiana Jones 2: The Adventure Continues. Other versions are detected and left alone
  (see the log).
- An ASI loader: [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), Win32 build, renamed to
  **`dinput8.dll`** (the game loads DirectInput 8).

Steps:
1. Copy `dinput8.dll`, `IndyAdventuresTweaks.asi` and `IndyAdventuresTweaks.ini` into the game folder, next to
   `LEGOIndy2.exe`.
2. **Linux / Steam Deck (Proton):** Wine only uses a native `dinput8.dll` if you tell it to. Add this to the game's
   launch options in Steam:
   ```
   WINEDLLOVERRIDES="dinput8=n,b" %command%
   ```
3. Start the game. `IndyAdventuresTweaks.log` appears next to the `.asi`, for example:
   ```
   IndyAdventuresTweaks 0.1
   Frame rate: screen's refresh rate on, limit 120 fps
   CreateDevice: full screen 3840x1080 asked at 60 Hz -> the screen's own rate
   Stutter fix: on (frame-sleep function found at 0x00656F00)
   ```

To uninstall, delete `IndyAdventuresTweaks.asi`.

## Settings (`IndyAdventuresTweaks.ini`)

```ini
[IndyAdventuresTweaks]
FixStutter = on
FrameRateLimit = 120
UnlockRefreshRate = on
```

| Key | Meaning |
|---|---|
| `FixStutter` | `on` (default): the game no longer drops to 60 fps while it loads the next area. `off`: as the original game. |
| `FrameRateLimit` | Frame rate cap. `0` = no cap (with vsync, the screen's refresh rate). Above 100 some jumps fail (see [Known issues](#known-issues)). |
| `UnlockRefreshRate` | `on` (default): in full screen, use the screen's real refresh rate instead of the game's 60 Hz. `off`: whatever the game asks for. |

## Building from source

On Arch / CachyOS:

```sh
sudo pacman -S mingw-w64-gcc
make          # builds IndyAdventuresTweaks.asi
```

Any i686 MinGW-w64 toolchain (`i686-w64-mingw32-gcc`) works on other systems.

## How it works (short version)

- `.asi` files are ordinary Windows DLLs with another extension. The game loads the ASI loader (`dinput8.dll`) as if
  it were DirectInput, and the loader loads every `.asi` in the folder.
- The Steam executable is protected by SteamStub, which decrypts the code at start-up. The mod waits for the expected
  code to appear before patching.
- Hitches: the function that sleeps while something loads (called every frame; at `0x656F00` in the Steam exe) is
  found by its code and made to return at once. The log says where it was found.
- Frame rate: the mod hooks the creation of the Direct3D 9 device (`IDirect3D9::CreateDevice` and
  `IDirect3DDevice9::Reset`) to ask for the screen's real refresh rate, and `IDirect3DDevice9::Present` to cap the
  frame rate.

The full story is in [docs/RESEARCH.md](docs/RESEARCH.md).

## Bugs and contributing

If you find a bug, something that does not work well or a new problem in the game, for example at high frame rates, open
an [issue](https://github.com/MathiusSolis/indy-adventures-tweaks/issues) in this repository. It helps a lot to say:
- in which level it happens, and when;
- your frame rate, and whether you play on Windows or Linux;
- whether it also happens without the mod;
- the mod's log file (`IndyAdventuresTweaks.log`).

If you want to fix it yourself, pull requests are welcome. The idea is to gather the improvements here, so that they
are useful to everyone.

## Related

The same kind of fixes for other LEGO games:
- LEGO Indiana Jones: The Original Adventures: [indy-tweaks](https://github.com/MathiusSolis/indy-tweaks).
- LEGO Pirates of the Caribbean: [pirates-tweaks](https://github.com/MathiusSolis/pirates-tweaks).
- LEGO Star Wars: The Complete Saga: [complete-tweaks](https://github.com/MathiusSolis/complete-tweaks).
- LEGO Star Wars II: [trilogy-tweaks](https://github.com/MathiusSolis/trilogy-tweaks).
- LEGO Star Wars (2005): [lsw-tweaks](https://github.com/MathiusSolis/lsw-tweaks).
- LEGO Batman 2: DC Super Heroes: [lego-batman2-tweaks](https://github.com/MathiusSolis/lego-batman2-tweaks).
- The LEGO Movie Videogame: [lego-movie-tweaks](https://github.com/MathiusSolis/lego-movie-tweaks).
- LEGO Jurassic World: [lego-jurassic-world-tweaks](https://github.com/MathiusSolis/lego-jurassic-world-tweaks).
- LEGO Marvel's Avengers: [lego-marvel-avengers-tweaks](https://github.com/MathiusSolis/lego-marvel-avengers-tweaks).
- LEGO Marvel Super Heroes: [lego-marvel-super-heroes-tweaks](https://github.com/MathiusSolis/lego-marvel-super-heroes-tweaks).
- LEGO Harry Potter: Years 5-7: [lego-harry-potter-years-5-7-tweaks](https://github.com/MathiusSolis/lego-harry-potter-years-5-7-tweaks).
- LEGO Harry Potter Collection: [lego-harry-potter-collection-tweaks](https://github.com/MathiusSolis/lego-harry-potter-collection-tweaks).

## Credits

- [PCGamingWiki](https://www.pcgamingwiki.com/wiki/Lego_Indiana_Jones_2:_The_Adventure_Continues): the note about
  the jump above 100 fps and the refresh rate stuck at 60 Hz.
- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by ThirteenAG.
- Tools: Ghidra, capstone, gdb, Linux `perf`, GNU binutils / MinGW-w64.

## License

GPL-3.0-only, see [LICENSE](LICENSE). LEGO, Indiana Jones and the game belong to their respective owners. This
repository contains no game files.
