# Modding

Mod support is early: the game finds mods, works out a load order and logs it
to `debug.log`. A mod can change gameplay values through its own
`worldconfig.txt`, replace any game file with a loose copy, and ship themes and
fonts.

For a working example, see [`examples/mods/nightshell`](examples/mods/nightshell):
a dark terminal theme with a monospace font, high-res HUD icons and a few
gameplay tweaks. Copy its folder into `mods/` to try it.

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
| `mod.txt` | Name, version and so on (see above). |
| `worldconfig.txt` | Overlaid on the shipped `worldconfig.txt`. Only include the keys you change. |
| Any game file, e.g. `graphics/hud/email@2x.png` | Used instead of the game's copy, at the same path as inside the `.dat` archives. |
| `<theme name>/theme.txt` plus images | A theme. It shows up on the main menu's Themes screen. |
| `fonts/body.ttf` or `<theme name>/fonts/body.ttf` | Font for body text and labels (headings keep the Dungeon font). |

`worldconfig.txt` files are read in this order, each on top of the last:
the game's own, then each enabled mod's in load order, then the one in your
user folder.

When the game opens a file it looks, in order, in each enabled mod (the last
one in the load order first), then next to the game, then in the `.dat`
archives. The first copy found wins.

## Replacing art

There are two ways to replace art, and both work from a mod folder or from
next to the game:

- **Loose files.** Put a file at the same path as inside the `.dat` archives
  (for example `graphics/hud/email.tif`). It is used instead of the archived
  one, whatever theme is picked.
- **Themes.** A folder with a `theme.txt` (like `graphics/theme.txt` in
  `patch.dat`) shows up on the main menu's Themes screen. Images in it replace
  the matching `graphics/` images one file at a time, and `theme.txt` sets the
  UI colours. Themes only apply when picked, so they are the better choice for
  a look players can switch off.

### theme.txt

Three header lines, then one colour per line as red, green and blue from 0 to
1. Lines starting with `;` are comments. Colours you leave out use the default
theme's value.

```
NAME:       Nightshell
AUTHOR:     Someone
COMMENT:    One line shown on the Themes screen

Background                  0.04    0.05    0.06
TitleText                   0.18    0.83    0.75
```

The colour names are `Background`, `DefaultText`, `DimmedText`, `MenuText`,
`TitleText`, `TextBorder`, `ButtonNormalA/B`, `ButtonHighlightedA/B`,
`ButtonClickedA/B`, `PanelBackgroundA/B`, `PanelBorder`, `PanelHighlightA/B`,
`PanelHighlightBorder`, `DarkPanelA/B` and `PasswordBoxBackground`. The `A`
and `B` pairs are the two ends of a gradient.

The world map has its own colours, which the default theme leaves out (so it
keeps the original look):

| Name | What | Default |
|---|---|---|
| `WorldMapRoute` | Your connection's route line and dots | white |
| `WorldMapTrace` | The part of the route already traced (needs the HUD upgrade) | red |
| `WorldMapBorder` | Map borders, info box border, zoom bar | blue |
| `WorldMapBorderHighlight` | Small map border when hovered | light blue |
| `WorldMapLocation` | Location squares | white |
| `WorldMapMission` | Locations for your current missions | green |
| `WorldMapColoured` | Locations you've highlighted | orange |
| `WorldMapAccount` | Box round locations you have an account on | white |
| `WorldMapText` | Location names and the info box text | white |
| `WorldMapInfoA/B` | Info box gradient | dark blue |
| `WorldMapZoomSlider` | Zoom slider | dark blue |

The map pictures are `worldmaplarge.tif` (stretched to the large map, about
595x316 at 1x) and `worldmapsmall.tif` (188x100). Land in your picture should
line up with the original, since the game places locations using its own mask.
Nightshell ships `@4x` PNG dot-matrix versions drawn from the mask by
`examples/tools/make_nightshell_map.py`.

Lists, tool windows, the task manager and a few server screens have their own
colours too, also left out of the default theme:

| Name | What | Default |
|---|---|---|
| `ListRowA/B` | Row stripes in file, log and share lists | dark blue / black |
| `ToolA/B` | Tool window background (File Copier, Log Deleter and so on) | blue grey |
| `ToolHighlightedA/B`, `ToolClickedA/B` | Tool window when hovered or clicked | lighter blue grey |
| `ToolHighlight` | Tool window border when hovered | blue |
| `TaskButtonA/B` (and `Highlighted`, `Clicked`) | CPU usage task buttons | blue |
| `TaskBarLow`, `TaskBarHigh` | CPU usage bars, short to long | green, blue |
| `TaskText` | CPU usage text | white |
| `SecurityOn`, `SecurityOff` | Security system boxes on a server | blue, dark blue |
| `ConsoleText` | Text on server consoles | light green |

Panel borders, panel backgrounds and plain white text on most screens now use
`PanelBorder`, `PanelBackgroundA/B` and `DefaultText`. Some screens still use
colours that are fixed in the code and ignore the theme, for example the
memory bank, LAN view, voice analyser and BBS ratings.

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

## Fonts

Body text and labels can use any TrueType font. The game looks for
`<theme name>/fonts/body.ttf` for the picked theme first, then `fonts/body.ttf`,
in mods and next to the game like any other loose file. Headings keep the
Dungeon font. Fonts are loaded at startup, so after picking a theme with its own
font, restart the game. Plain fonts usually need `graphics_textscale` at about
160 to 180 to read well. Only ship fonts whose licence allows it, such as the
SIL Open Font License, and include the licence file.

The world map mask (`worldmaplarge_mask_new.tif`) decides where locations are
placed when a new world is generated. It is not looked up this way, and changing
it changes world generation.

## For code

`uplink/src/app/modloader.h`: `InitialiseMods()` runs in `Init_App`.
`GetNumMods()` / `GetMod(i)` give enabled mods in load order, and
`GetModFilePath(i, "relative/path", buf, size)` finds a file inside one.
`InitialiseMods()` also adds each enabled mod folder as a redshirt search path
(`RsAddSearchPath`), so `RsArchiveFileOpen` and `RsArchiveFileLoaded` see mod
files first. `RsFindLooseFile` finds a loose file without touching the archives.

`uplink/src/game/data/softwareregistry.h`: every program the game knows about
(shop versions and the task that runs it). `SoftwareRegistry::Initialise()`
registers the built-in software in `Init_Game`. The shop, `GiveAllSoftware`
and `TaskManager::RunSoftware` all read from it, so new entries added with
`Define` / `AddVersion` / `SetTaskFactory` show up everywhere.
