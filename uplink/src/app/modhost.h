#ifndef _included_modhost_h
#define _included_modhost_h

// ModHost.h
// Loads code mods and implements the code mod API (modapi/uplink_plugin.h).
//
// A code mod is a normal mod folder (see app/modloader.h) that also has:
//     main.lua             - a Lua script, run in a sandbox (app/modlua.h)
//     plugin = <name>      - in mod.txt: a native plugin, <name>.dll on
//                            Windows or <name>.dylib on macOS, next to
//                            mod.txt (app/modnative.h). Only loaded when the
//                            game_nativemods option is 1.
//     api = <number>       - in mod.txt: the code mod API version the mod
//                            was written for. Mods asking for a newer API
//                            than the game's are not loaded.
//
// Both kinds register missions and software through the same UplinkHost
// function table, so the Lua API is a thin layer over it.
//
// If a mod's script raises an error, the mod is turned off for the rest of
// the session (its missions stop appearing and its tools stop starting) and
// the error goes to debug.log.

#include <string>

#include "modapi/uplink_plugin.h"

class Mission;

// A mission type registered by a mod
struct ModMissionType
{
    std::string         id;             // "modfolder:name", saved with each mission
    std::string         modfolder;
    int                 weights [UPLINK_NUM_RATINGS];
    UplinkMissionGenerateFn generate;
    UplinkMissionCheckFn    checkComplete;
    void               *userdata;
};

// Runs every enabled mod's main.lua and native plugin. Call once at startup,
// after InitialiseMods and SoftwareRegistry::Initialise.
void InitialiseCodeMods ();
void ShutdownCodeMods ();

// The API table handed to native plugins and wrapped by the Lua layer
const UplinkHost *GetModHost ();

// Turns a mod off for the rest of the session, logging why
void DisableCodeMod ( const char *modfolder, const char *reason );
bool IsCodeModActive ( const char *modfolder );

// Mission types registered by active mods
int ModMissionTypeCount ();
const ModMissionType *GetModMissionType ( int index );
const ModMissionType *FindModMissionType ( const char *id );     // NULL if missing or its mod is off

// Mission data is stored in the mission's completion B to E fields
void ModMissionSetData ( Mission *mission, const char *data );
void ModMissionGetData ( Mission *mission, char *result, size_t resultsize );

#endif // _included_modhost_h
