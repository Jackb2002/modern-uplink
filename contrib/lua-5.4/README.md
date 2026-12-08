# Lua 5.4.8

Unmodified Lua 5.4.8 source (tag `v5.4.8` of https://github.com/lua/lua),
used by code mods (see `MODDING.md` and `uplink/src/app/modlua.cpp`).

The game builds it with Lua's own single-file build: `uplink/src/app/lua_core.c`
includes `src/onelua.c` with `MAKE_LIB`. The standalone interpreter (`lua.c`,
`luac.c`) and the test files are left out.

Licence: MIT, see `LICENSE`.
