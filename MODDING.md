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

## For code

`uplink/src/app/modloader.h`: `InitialiseMods()` runs in `Init_App`.
`GetNumMods()` / `GetMod(i)` give enabled mods in load order, and
`GetModFilePath(i, "relative/path", buf, size)` finds a file inside one.
