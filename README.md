# Modern Uplink

<img src="docs/graphics/devcd.gif" alt="uplink" width="250" height="250" align="right">

A modernisation of the **Uplink** source code (Introversion Software, 2001), targeting clean builds on modern macOS (and Windows, in progress) with quality-of-life improvements and re-enabled features.

Based on the [Uplink Developer CD](http://www.uplink.co.uk/developer/developercd.html) source release.

---

## What's been done

### macOS build
- Builds and runs natively on Apple Silicon and Intel Macs
- Uses Homebrew dependencies: SDL2, SDL2\_mixer, FreeType, libjpeg
- `run.sh` at the repo root launches the game from the correct working directory
- macOS settings (Homebrew paths, SDL2 libraries) live in the Darwin branch of `uplink/src/Makefile`

### SDL\_Renderer migration (OpenGL removed on macOS)
The original renderer used OpenGL 1.x fixed-function. All rendering has been rewritten to use SDL2's `SDL_Renderer` API, and the macOS build no longer links OpenGL. The Windows project files still link `opengl32`, `glu32` and FTGL and have not been cleaned up yet.

- **Gfx2d abstraction layer** — thin wrapper over SDL\_Renderer for filled rects, gradient quads (`SDL_RenderGeometry`), lines, and clip rects
- **Image caching** — `Image` objects now cache an `SDL_Texture`; texture is lazily created and invalidated on pixel mutation
- **Text rendering** — text rendered with SDL2\_ttf via `TTF_RenderUTF8_Blended` + `SDL_CreateTextureFromSurface`
- **World map** — rendered via SDL\_Texture with src rect for scroll/zoom
- **No OpenGL framework on macOS** — `otool -L` shows no OpenGL dependency

### TooManySecrets cheat menu re-enabled
- Press **F1** while a debugger is attached to open the cheat/debug screen
- macOS: uses `sysctl` P\_TRACED check; Windows: `IsDebuggerPresent()`
- Also enabled via `CHEATMODES_ENABLED` preprocessor flag
- Protected by `game->IsRunning()` guard to prevent menu opening on title screen

### WorldConfig — tunable gameplay constants
`uplink/src/game/data/worldconfig.h` centralises ~190 gameplay values (previously scattered `#define`s in `data.h`) into a single `WorldConfig` struct with a global `g_WorldConfig`. They are loaded at startup from `worldconfig.txt`, a plain `key = value` file covering world size, starting money and hardware, trace and hack speeds, mission pay and difficulty, loans and mission type chances.

- The default file lives at `uplink/data/worldconfig.txt` and is copied next to the executable by the macOS Makefile and the Visual Studio post-build step
- A `worldconfig.txt` in the user folder (next to `debug.log` and saves) is read on top of it, so a mod can change just a few values
- Any missing or invalid key keeps its built-in default, and problems are logged with the line number

### Mission registry
`missiongenerator.cpp` no longer uses switch statements for mission dispatch. Each mission type registers a `MissionTypeEntry` with generate/isComplete function pointers and a probability array. New mission types can be added without touching existing code.

### Command palette
- Press **F2** in game to open a launcher for the software in your gateway memory
- Type part of a program's name, pick with the arrow keys or mouse, press Enter to run it (Esc closes)
- Runs software exactly like the software menu does, and uses the theme's panel, button and text colours

### Compiler modernisation
- Replaced `-w` (suppress all warnings) with `-Wall` plus targeted suppressions
- Fixed real bugs surfaced by warnings:
  - `UplinkPrintAssert` macro: used `x` instead of `#x` (pointer printed as string)
  - `UplinkStrncpy`/`UplinkSnprintf`: `%d` → `%zu` for `size_t` arguments
  - Font loading: bitwise `&` → logical `&&` (short-circuit evaluation)
  - `recordbank.cpp`: uninitialised `oplocation` pointer
  - `networkserver.cpp`: `time_t` printed with `%d` instead of `%ld`
  - Overloaded-virtual hiding in `PhoneDialler` and `KeyboardInterface`
- Stripped all `#include <GL/gl.h>` / `#include <GL/glu.h>` from ~85 files
- SDL2 input: `SDL_KEYDOWN` handler routes control keys (backspace, delete, enter, escape, tab) that SDL2 does not fire `SDL_TEXTINPUT` for

### Windows build
- Builds via Visual Studio (`uplink/src/Uplink_vs2026.sln`) from a fresh clone, using the SDL2, SDL2\_mixer and SDL2\_ttf VC dev packages committed under `contrib/`
- The Debug post-build step copies the game's `*.dat` files from the Steam install (`C:\Program Files (x86)\Steam\steamapps\common\Uplink`). Set an `UplinkDataDir` environment variable (or `/p:UplinkDataDir=...`) to use another folder; if none are found it warns and the build still succeeds
- Music (MikMod `.uni` modules) plays through the vendored libmikmod 3.3.13 under `contrib/libmikmod/`, because the official SDL2\_mixer package can't load them
- Still links OpenGL and FTGL (see above)
- TooManySecrets enabled on Windows via `IsDebuggerPresent()` and `CHEATMODES_ENABLED`

---

## Building on macOS

```bash
brew install sdl2 sdl2_mixer sdl2_ttf freetype jpeg

# 1. Build the Introversion libraries in lib/
make -C lib

# 2. Build the game
cd uplink/src
make -j$(sysctl -n hw.ncpu)
```

The game also links `tcp4u`, `irclib` and `unrar` from `contrib/`, which need to be built first if they aren't already.

The game data (`*.dat`) is not in this repo. Copy it from your own copy of Uplink into `uplink/src/lib/`. For the Steam version on macOS:

```bash
rsync -uv "$HOME/Library/Application Support/Steam/steamapps/common/Uplink/Uplink.app/Contents/Resources/"*.dat uplink/src/lib/
```

Then run from the repo root:
```bash
bash run.sh
```

## Linux

Not working yet. The non-macOS branch of `uplink/src/Makefile` and `BUILDING.linux` still describe the original 2001 toolchain (autopackage, SDL 1.2, OpenGL).

---

## Repository layout

```
contrib/        Third-party libs (SDL, freetype, FTGL, libjpeg, zlib, etc.)
docs/           Original Developer CD documentation
lib/            8 Introversion internal libraries (eclipse, gucci, soundgarden, …)
uplink/src/     Main game source (206 .cpp, 207 .h files)
tools/          Encryption, language, debug utilities
```

---

## Original Developer CD

> Introversion Software has released the Uplink Developer CD, containing the complete source code to Uplink and all supporting tools and libraries. This really is a fantastic opportunity for people to do whatever they want with the Uplink source code — new mission types, new plot, new computer types, new easter eggs.

- [License Agreement](docs/license.html)
- [Quick source code tour](docs/quick%20source%20tour.html)
- [Directory listing](docs/directory%20listing.html)
