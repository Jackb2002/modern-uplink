#ifndef _included_modnative_h
#define _included_modnative_h

// ModNative.h
// Loads native code mod plugins: <modpath><name>.dll on Windows,
// <modpath><name>.dylib on macOS, <modpath><name>.so elsewhere.
//
// Native plugins run with the game's full access to the computer and can
// crash it, so they are only loaded when the game_nativemods option is 1.
// See modapi/uplink_plugin.h for what a plugin exports.

// Returns false (and logs why) if the plugin couldn't be loaded or its init
// returned 0; the mod is then turned off.
bool ModNative_LoadPlugin ( const char *modfolder, const char *modpath, const char *pluginname );

// Calls every plugin's uplink_plugin_shutdown and unloads them
void ModNative_Shutdown ();

#endif // _included_modnative_h
