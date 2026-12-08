/*
    lua_core.c
    Builds the vendored Lua 5.4 (contrib/lua-5.4) into the game as a library,
    using Lua's own single-file build. Used by code mods, see app/modlua.cpp.
*/

#define MAKE_LIB
#include "onelua.c"
