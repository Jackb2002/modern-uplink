# Nightshell (example mod)

A small mod that shows what modern-uplink mods can do:

- `mod.txt`: name, version and description, logged in `debug.log`
- `worldconfig.txt`: three gameplay tweaks (start cash, start memory, log deleter speed)
- `nightshell/`: a theme folder. It shows up on the main menu's Themes screen.
  - `theme.txt`: a dark palette with teal accents and amber highlights
  - `hud/*@2x.png`: redrawn HUD icons at double resolution, sharp when the UI is scaled up
  - `worldmaplarge@4x.png`, `worldmapsmall@4x.png`: dot-matrix world maps, plus
    world map colours in `theme.txt` (teal route, amber trace)
  - `*@2x.png`, `mainmenu/`, `software/`, `lan/`, `irc/`, `hud/irc*`, `hud/lan*`:
    redrawn shared buttons (close, up, down, add, link, proceed), access
    granted/denied, main menu icons, tool window buttons, LAN nodes and IRC
    smileys
  - `fonts/body.ttf`: JetBrains Mono (no-ligature build) for body text, used when the theme is selected

Install: copy this `nightshell` folder into `mods/` next to the game or in your
user folder, start the game, then pick Nightshell on the Themes screen. The body
font is picked up the next time the game starts.

## Licences

- Icons and palette: original work made for modern-uplink, drawn by
  `examples/tools/make_nightshell_icons.py` and
  `examples/tools/make_nightshell_ui.py`. Nothing copied from other games.
- Not redrawn (they're illustrations, so the originals are kept): agent photos,
  gateway and upgrade pictures, awards, the phone dialler, the voice analyser,
  start screens and logos.
- Dot-matrix maps: drawn by `examples/tools/make_nightshell_map.py` from the
  game's own world map mask so land lines up with location placement.
- `nightshell/fonts/body.ttf`: JetBrains Mono NL 2.304, Copyright 2020 The
  JetBrains Mono Project Authors, under the SIL Open Font License 1.1
  (`nightshell/fonts/OFL.txt`).
