# Modding

Mod support is early: the game finds mods, works out a load order and logs it
to `debug.log`. A mod can change gameplay values through its own
`worldconfig.txt`, and code mods can add new missions and software tools with
Lua scripts or native plugins (see [Code mods](#code-mods)). Overriding
graphics, data and sounds is planned.

## Where mods go

Each mod is a folder inside a `mods` folder. The game looks in two places:

- `mods/` next to the game executable
- `mods/` in your user folder (the one with your saves and `debug.log`), which
  the game creates on first run

If both have a mod with the same folder name, the user folder's copy is used.

## mod.txt

Optional. Same `key = value` format as `worldconfig.txt`, `#` starts a comment.

```
name        = Harder Banks
version     = 1.0
author      = Jack
description = Fewer banks, bigger loans
enabled     = 1
```

`name` defaults to the folder name. `enabled = 0` turns the mod off.

## Load order

Put a `modlist.txt` in `mods/` (the user folder's copy is used if there is one,
otherwise the game folder's). List mod folder names one per line. They load top
to bottom, so later mods override earlier ones. Put `-` in front of a name to
turn it off.

```
# load order
harder-banks
-old-test-mod
my-tweaks
```

Mods not in the list load after the listed ones, in alphabetical order. With no
`modlist.txt`, everything loads alphabetically.

## What a mod can contain

| File | Effect |
|---|---|
| `worldconfig.txt` | Overlaid on the shipped `worldconfig.txt`. Only include the keys you change. |
| `main.lua` | Runs when the game starts. See [Code mods](#code-mods). |
| a native plugin | Named by `plugin =` in `mod.txt`. See [Native plugins](#native-plugins). |

`worldconfig.txt` files are read in this order, each on top of the last:
the game's own, then each enabled mod's in load order, then the one in your
user folder.

## Replacing art

Mods can't ship images yet. Until they can, there are two ways to replace art:

- **Loose files.** Put a file at the same path as inside the `.dat` archives
  (for example `graphics/hud/email.tif` next to the game). The loose file is
  used instead of the archived one.
- **Themes.** A folder next to the game with a `theme.txt` (like
  `graphics/theme.txt` in `patch.dat`) shows up on the main menu's Themes
  screen. Images in it replace the matching `graphics/` images one file at a
  time, and `theme.txt` sets the UI colours.

For each image the game asks for, for example `hud/email.tif`, it looks for
these files in order and uses the first one it finds:

1. `hud/email@4x.png`, `hud/email@4x.tif`
2. `hud/email@3x.png`, `hud/email@3x.tif`
3. `hud/email@2x.png`, `hud/email@2x.tif`
4. `hud/email.png`
5. `hud/email.tif`

An `@Nx` image is drawn at 1/N of its pixel size, so a 64x64 `email@2x.png`
fills the same 32x32 spot as the original but stays sharp when the UI is scaled
up. Make high-res art exactly N times the original size. High-res images are
smoothed when scaled; original-size art keeps hard pixel edges.

PNGs can have transparency. Buttons that used a solid background colour for
transparency still do that for PNGs, so keep the same background colour if you
redraw one of those.

The world map mask (`worldmaplarge_mask_new.tif`) decides where locations are
placed when a new world is generated. It is not looked up this way, and changing
it changes world generation.

## Code mods

A code mod adds new behaviour: new mission types, new software tools, news
stories and emails. Write it in Lua (a `main.lua` in the mod folder) or as a
native plugin (a `.dll` / `.dylib`). Both use the same API, defined in
`uplink/src/modapi/uplink_plugin.h`.

Two examples ship in `examples/`:

- `examples/mods/plant-evidence/`: Lua. A "plant evidence" mission type and
  the Log Scrubber tool.
- `examples/plugins/file-shredder/`: C. The File Shredder tool.

Copy a folder into `mods/` to try it. `debug.log` shows what each mod
registered, and any errors.

Add `api = 1` to `mod.txt`: it's the API version the mod was written for. The
game won't load a mod that needs a newer API than it has.

### Lua

`main.lua` runs once at startup, before any game is loaded, so it only
registers things. World functions (computers, files, the player) work inside
the callbacks, which run during the game.

Each mod gets its own sandboxed Lua 5.4. There's no `io`, `os`, `debug`,
`load` or `dofile`. `require("name")` loads `name.lua` from the mod's own
folder (`require("tools.scrubber")` loads `tools/scrubber.lua`). A script that
raises an error, runs for more than about a tenth of a second without
returning, or uses more than 64 MB is stopped, and the mod is turned off until
the game restarts. `print` writes to `debug.log`.

**Missions**

```lua
uplink.missions.register {
  name = "plant_evidence",     -- saved with each mission, keep it stable
  weight = 8,                  -- roughly % of new missions that are this type
  min_rating = 3,              -- for Uplink ratings min_rating..max_rating
  -- or: weights = { [3] = 5, [4] = 10, ... } by rating (0 to 16)

  generate = function(employer)
    -- return nil to skip, or:
    return {
      description = "One line for the BBS",            -- required
      fulldetails = "Shown after accepting",           -- required
      details     = "Shown before accepting",          -- optional, generated if missing
      payment = 3000, difficulty = 3,                  -- optional
      min_rating = 3, accept_rating = 4,               -- optional
      why_so_much_money = "...", how_secure = "...", who_is_the_target = "...",
      links = { ip1, ip2 },                            -- added to the player's links
      data  = { target = ip2, file = "x.dat" },        -- saved with the mission, max 250 characters
    }
  end,

  -- When the player replies to the mission email
  check = function(mission, reply)
    -- mission.data is the table from generate (numbers come back as numbers)
    -- reply.from, reply.subject, reply.body, reply.attachment (title, encrypted, compressed) or nil
    return true                     -- done: the player is paid
    -- or: return false, "Reason emailed back to the player"
  end,
}
```

Missions from mods are saved with their type name. If the mod is removed,
the mission stays in the player's list, and replying to it says the mod
isn't loaded.

**Software**

```lua
uplink.software.define {
  name = "Log_Scrubber",       -- underscores show as spaces
  type = "security",           -- fileutil, driver, security, cracker, bypasser, lan or other
  icon = "software/log.tif",   -- any image the game or your mod has
  follow_mouse = true,         -- the window follows the mouse until it's pointed at something
  versions = {
    { version = 1, cost = 3000, size = 2, description = "LOG SCRUBBER V1.0\n..." },
  },

  on_start  = function(tool) end,
  on_target = function(tool, target) end,   -- target.kind, target.ip, target.index
  on_tick   = function(tool, ticks) end,    -- about 10 ticks a second
  on_stop   = function(tool) end,
}
```

`tool` is a table that lives as long as the running tool, so keep its state
in it (`tool.ip = target.ip`). It has `tool.version`, `tool.name`,
`tool:set_progress(0 to 1)`, `tool:set_caption(text)` and `tool:finish()`.
`target.kind` is `"logbank"`, `"databank"`, `"recordbank"`, `"computer"`,
`"lan"` or `"other"`. Defining software with the name of a built-in program
changes that program.

**Everything else**

| Function | Returns |
|---|---|
| `uplink.world.random_computer(type)` | IP of a random targetable computer. `type`: `"any"`, `"internal"`, `"public"`, `"bank"`, `"lan"`, `"mainframe"` |
| `uplink.world.computer(ip)` | `{ ip, name, company }` or nil |
| `uplink.world.files(ip)` | list of `{ index, title, size, encrypted, compressed }` |
| `uplink.world.has_file(ip, title)` | true or false |
| `uplink.world.add_file(ip, title, size, encrypted)` | true or false |
| `uplink.world.delete_file(ip, title)` | number of files deleted |
| `uplink.world.logs(ip)` | list of `{ index, date, from_ip, from_name, text, type, suspicious, deleted }` |
| `uplink.world.delete_log(ip, index)` | true or false. Leaves a "deleted" marker, like Log Deleter V1.0 |
| `uplink.player.handle()`, `.connected_ip()`, `.rating()`, `.balance()` | the player's details |
| `uplink.news.post(headline, details)` | adds a news story |
| `uplink.email.send(from, subject, body)` | emails the player |
| `uplink.random(min, max)`, `uplink.random_company()`, `uplink.date()` | |
| `uplink.log(...)` | writes to `debug.log` |
| `uplink.api_version`, `uplink.game_version`, `uplink.mod` | |

### Native plugins

A native plugin is a shared library built from C or C++ against
`uplink/src/modapi/uplink_plugin.h`. Name it in `mod.txt` without the
extension:

```
plugin = file_shredder
```

The game loads `file_shredder.dll` on Windows or `file_shredder.dylib` on
macOS from the mod folder. Windows builds of the game are 32-bit, so build a
32-bit DLL. `examples/plugins/file-shredder/` has `build.bat` and `build.sh`.

Native plugins can do anything on your computer and can crash the game, so
they only load when **Native mods** (`game_nativemods`) is turned on in the
game options. Only turn it on for mods you trust.

A plugin exports `uplink_plugin_api_version`, `uplink_plugin_init` and
`uplink_plugin_shutdown`. `uplink_plugin_init` gets the `UplinkHost` function
table and registers missions and software with it; the header explains each
function.

## For code

`uplink/src/app/modloader.h`: `InitialiseMods()` runs in `Init_App`.
`GetNumMods()` / `GetMod(i)` give enabled mods in load order, and
`GetModFilePath(i, "relative/path", buf, size)` finds a file inside one.

`uplink/src/game/data/softwareregistry.h`: every program the game knows about
(shop versions and the task that runs it). `SoftwareRegistry::Initialise()`
registers the built-in software in `Init_Game`. The shop, `GiveAllSoftware`
and `TaskManager::RunSoftware` all read from it, so new entries added with
`Define` / `AddVersion` / `SetTaskFactory` show up everywhere.

`uplink/src/app/modhost.h`: loads code mods (`InitialiseCodeMods()` in
`Init_Game`, after the software registry) and implements `UplinkHost`.
`app/modlua.cpp` is the Lua layer, `app/modnative.cpp` loads plugins and
`interface/taskmanager/scripttool.cpp` is the window for tools from mods.
Missions from mods use `MISSION_SCRIPTED`: `completionA` holds the type id
and `completionB` to `E` the mod's data, so saves need no format change.
