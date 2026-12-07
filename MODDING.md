# Modding

Mod support is early: the game finds mods, works out a load order and logs it
to `debug.log`. Right now a mod can only change gameplay values through its own
`worldconfig.txt`. Overriding graphics, data and sounds is planned.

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

## For code

`uplink/src/app/modloader.h`: `InitialiseMods()` runs in `Init_App`.
`GetNumMods()` / `GetMod(i)` give enabled mods in load order, and
`GetModFilePath(i, "relative/path", buf, size)` finds a file inside one.

`uplink/src/game/data/softwareregistry.h`: every program the game knows about
(shop versions and the task that runs it). `SoftwareRegistry::Initialise()`
registers the built-in software in `Init_Game`. The shop, `GiveAllSoftware`
and `TaskManager::RunSoftware` all read from it, so new entries added with
`Define` / `AddVersion` / `SetTaskFactory` show up everywhere.
