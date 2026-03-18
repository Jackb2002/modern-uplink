# Modern Uplink

<img src="docs/graphics/devcd.gif" alt="uplink" width="250" height="250" align="right">

A modernisation of the **Uplink** source code (Introversion Software, 2001), targeting clean builds on modern macOS and Windows with quality-of-life improvements and re-enabled features.

Based on the [Uplink Developer CD](http://www.uplink.co.uk/developer/developercd.html) source release.

---

## What's been done

### macOS build
- Builds and runs natively on Apple Silicon and Intel Macs
- Uses Homebrew dependencies: SDL2, SDL2\_mixer, FreeType, libjpeg
- `run.sh` at the repo root launches the game from the correct working directory
- Compiler auto-detected (clang/gcc) in `standard.mk`

### SDL\_Renderer migration (OpenGL removed)
The original renderer used OpenGL 1.x fixed-function. All rendering has been rewritten to use SDL2's `SDL_Renderer` API, removing the OpenGL dependency entirely.

- **Gfx2d abstraction layer** — thin wrapper over SDL\_Renderer for filled rects, gradient quads (`SDL_RenderGeometry`), lines, and clip rects
- **Image caching** — `Image` objects now cache an `SDL_Texture`; texture is lazily created and invalidated on pixel mutation
- **Text rendering** — FreeType/FTGL text rendered via `TTF_RenderUTF8_Blended` + `SDL_CreateTextureFromSurface`
- **World map** — rendered via SDL\_Texture with src rect for scroll/zoom
- **No OpenGL framework** — `otool -L` shows no OpenGL dependency

### TooManySecrets cheat menu re-enabled
- Press **F1** while a debugger is attached to open the cheat/debug screen
- macOS: uses `sysctl` P\_TRACED check; Windows: `IsDebuggerPresent()`
- Also enabled via `CHEATMODES_ENABLED` preprocessor flag
- Protected by `game->IsRunning()` guard to prevent menu opening on title screen

### WorldConfig — tunable gameplay constants
`uplink/src/game/data/worldconfig.h` centralises ~110 gameplay constants (previously scattered `#define`s in `data.h`) into a single `WorldConfig` struct with a global `g_WorldConfig`. Ready for config file / mod loading.

### Mission registry
`missiongenerator.cpp` no longer uses switch statements for mission dispatch. Each mission type registers a `MissionTypeEntry` with generate/isComplete function pointers and a probability array. New mission types can be added without touching existing code.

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
- Full Windows build working via Visual Studio
- TooManySecrets enabled on Windows via `IsDebuggerPresent()` and `CHEATMODES_ENABLED`

---

## Building on macOS

```bash
brew install sdl2 sdl2_mixer freetype jpeg
cd uplink/src
make -j$(sysctl -n hw.ncpu)
```

Then run:
```bash
bash run.sh
```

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
