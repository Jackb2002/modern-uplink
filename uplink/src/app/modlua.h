#ifndef _included_modlua_h
#define _included_modlua_h

// ModLua.h
// Runs code mods' main.lua files. Each mod gets its own Lua state, so mods
// can't see or break each other. The state is sandboxed: no file, OS or
// network access, require only loads .lua files from the mod's own folder,
// and a script that runs too long or uses too much memory is stopped.
//
// Scripts use the "uplink" table, a thin wrapper over the UplinkHost
// functions in modapi/uplink_plugin.h. MODDING.md documents it.

// Loads and runs a mod's main.lua. Returns false (and logs why) if it
// failed; the mod is then turned off.
bool ModLua_LoadMod ( const char *modfolder, const char *modpath, const char *mainluapath );

void ModLua_Shutdown ();

#endif // _included_modlua_h
