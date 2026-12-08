#ifndef _included_modloader_h
#define _included_modloader_h

// ModLoader.h
// Finds mods in the "mods" folders and works out the order to load them in.
//
// A mod is a subfolder of <app folder>/mods/ or <user folder>/mods/. If both
// have a mod with the same folder name, the user folder's copy is used.
//
// Each mod may contain mod.txt ('key = value' lines, '#' comments):
//     name        = Display name (defaults to the folder name)
//     version     = 1.0
//     author      = Someone
//     description = What it does
//     enabled     = 1            (0 turns the mod off)
//     api         = 1            (code mods only, see app/modhost.h)
//     plugin      = name         (code mods only, see app/modhost.h)
//
// Load order comes from mods/modlist.txt (the user folder's copy, else the
// app folder's): one mod folder name per line, loaded top to bottom, so later
// mods override earlier ones. A '-' before a name turns that mod off. Mods
// not named in the list load after the listed ones, in alphabetical order.
//
// What a mod can supply so far:
//     worldconfig.txt - overlaid on the shipped worldconfig.txt, before the
//                       user folder's worldconfig.txt
//     loose files     - any file at the same path as inside the .dat archives
//                       (e.g. graphics/hud/email@2x.png) replaces it. Mod
//                       folders are redshirt search paths, last mod first.
//     theme folders   - a subfolder with a theme.txt is listed on the Themes
//                       screen like a theme next to the game

#include <stddef.h>

#include "app/app.h"

#define MODS_DIRNAME        "mods"
#define MODINFO_FILENAME    "mod.txt"
#define MODLIST_FILENAME    "modlist.txt"

#define MAX_MODS            64
#define SIZE_MOD_FIELD      64
#define SIZE_MOD_TEXT       256

struct ModInfo
{
    char folder      [SIZE_MOD_FIELD];  // Folder name, used as the id in modlist.txt
    char path        [SIZE_APP_PATH];   // Full path to the mod folder, ending in '/'
    char name        [SIZE_MOD_FIELD];
    char version     [SIZE_MOD_FIELD];
    char author      [SIZE_MOD_FIELD];
    char description [SIZE_MOD_TEXT];
    bool enabled;
};

// Scans the mods folders, reads mod.txt and modlist.txt, and logs the result.
// Call once at startup, after app->path and app->userpath are set.
void InitialiseMods ();

// Enabled mods, in load order (index 0 loads first, the last one wins).
int GetNumMods ();
const ModInfo *GetMod ( int index );

// Builds the full path of relativePath inside a mod's folder. Returns false
// if the mod index is invalid, the path doesn't fit, or the file doesn't exist.
bool GetModFilePath ( int index, const char *relativePath, char *result, size_t resultSize );

#endif // _included_modloader_h
