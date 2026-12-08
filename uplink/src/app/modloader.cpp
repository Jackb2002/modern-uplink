// ModLoader.cpp
// Finds mods in the "mods" folders and works out the order to load them in.
// See modloader.h for the folder layout and file formats.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "app/modloader.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/miscutils.h"

#include "redshirt.h"

#include "mmgr.h"

namespace
{

ModInfo allMods [MAX_MODS];             // Every mod found, enabled or not
int numAllMods = 0;

int loadOrder [MAX_MODS];               // Indexes into allMods of enabled mods, in load order
int numLoaded = 0;

char *Trim ( char *s )
{
    while ( *s && isspace ( (unsigned char) *s ) ) ++s;
    char *end = s + strlen ( s );
    while ( end > s && isspace ( (unsigned char) end[-1] ) ) --end;
    *end = '\0';
    return s;
}

int CompareNoCase ( const char *a, const char *b )
{
    while ( *a && *b ) {
        int ca = tolower ( (unsigned char) *a );
        int cb = tolower ( (unsigned char) *b );
        if ( ca != cb ) return ca - cb;
        ++a; ++b;
    }
    return tolower ( (unsigned char) *a ) - tolower ( (unsigned char) *b );
}

// Copies src into dest, returns false (and leaves dest empty) if it doesn't fit
bool CopyString ( char *dest, size_t destSize, const char *src )
{
    if ( strlen ( src ) >= destSize ) {
        dest[0] = '\0';
        return false;
    }
    strcpy ( dest, src );
    return true;
}

int FindModByFolder ( const char *folder )
{
    for ( int i = 0; i < numAllMods; ++i )
        if ( CompareNoCase ( allMods[i].folder, folder ) == 0 )
            return i;
    return -1;
}

// Adds every subfolder of <basepath>mods/ to allMods. A folder that is
// already known is replaced, so later calls override earlier ones.
void ScanModsFolder ( const char *basepath )
{
    char modsdir [SIZE_APP_PATH];
    int len = snprintf ( modsdir, sizeof ( modsdir ), "%s%s/", basepath, MODS_DIRNAME );
    if ( len < 0 || len >= (int) sizeof ( modsdir ) ) return;

    DArray <char *> *subdirs = ListSubdirs ( modsdir );

    for ( int i = 0; i < subdirs->Size (); ++i ) {
        if ( !subdirs->ValidIndex ( i ) ) continue;
        char *folder = subdirs->GetData ( i );

        if ( folder[0] != '.' ) {
            char path [SIZE_APP_PATH];
            len = snprintf ( path, sizeof ( path ), "%s%s/", modsdir, folder );

            if ( len < 0 || len >= (int) sizeof ( path ) || strlen ( folder ) >= SIZE_MOD_FIELD ) {
                printf ( "ModLoader: skipping %s%s, the path is too long\n", modsdir, folder );
            }
            else {
                int index = FindModByFolder ( folder );
                if ( index == -1 ) {
                    if ( numAllMods >= MAX_MODS ) {
                        printf ( "ModLoader: skipping %s, only %d mods are supported\n", path, MAX_MODS );
                        delete [] folder;
                        continue;
                    }
                    index = numAllMods++;
                }
                else {
                    printf ( "ModLoader: %s overrides %s\n", path, allMods[index].path );
                }

                ModInfo &mod = allMods[index];
                memset ( &mod, 0, sizeof ( mod ) );
                CopyString ( mod.folder, sizeof ( mod.folder ), folder );
                CopyString ( mod.path, sizeof ( mod.path ), path );
                CopyString ( mod.name, sizeof ( mod.name ), folder );
                mod.enabled = true;
            }
        }

        delete [] folder;
    }

    delete subdirs;
}

void ReadModInfo ( ModInfo &mod )
{
    char filename [SIZE_APP_PATH];
    int len = snprintf ( filename, sizeof ( filename ), "%s%s", mod.path, MODINFO_FILENAME );
    if ( len < 0 || len >= (int) sizeof ( filename ) ) return;

    FILE *file = fopen ( filename, "r" );
    if ( !file ) return;

    char line [1024];
    int lineNumber = 0;

    while ( fgets ( line, sizeof ( line ), file ) ) {
        ++lineNumber;

        char *comment = strchr ( line, '#' );
        if ( comment ) *comment = '\0';

        char *text = Trim ( line );
        if ( *text == '\0' ) continue;

        char *equals = strchr ( text, '=' );
        if ( !equals ) {
            printf ( "ModLoader: %s:%d: expected 'key = value'\n", filename, lineNumber );
            continue;
        }
        *equals = '\0';
        char *key = Trim ( text );
        char *value = Trim ( equals + 1 );

        bool fits = true;
        if      ( CompareNoCase ( key, "name" ) == 0 )        fits = CopyString ( mod.name, sizeof ( mod.name ), value );
        else if ( CompareNoCase ( key, "version" ) == 0 )     fits = CopyString ( mod.version, sizeof ( mod.version ), value );
        else if ( CompareNoCase ( key, "author" ) == 0 )      fits = CopyString ( mod.author, sizeof ( mod.author ), value );
        else if ( CompareNoCase ( key, "description" ) == 0 ) fits = CopyString ( mod.description, sizeof ( mod.description ), value );
        else if ( CompareNoCase ( key, "enabled" ) == 0 )     mod.enabled = ( atoi ( value ) != 0 );
        else if ( CompareNoCase ( key, "api" ) == 0 ||
                  CompareNoCase ( key, "plugin" ) == 0 )      ;   // Code mod keys, read by app/modhost.cpp
        else printf ( "ModLoader: %s:%d: unknown key '%s'\n", filename, lineNumber, key );

        if ( !fits )
            printf ( "ModLoader: %s:%d: '%s' is too long, ignored\n", filename, lineNumber, key );
    }

    fclose ( file );

    if ( mod.name[0] == '\0' )
        CopyString ( mod.name, sizeof ( mod.name ), mod.folder );
}

void AddToLoadOrder ( int index, bool *placed )
{
    placed[index] = true;
    if ( allMods[index].enabled )
        loadOrder[numLoaded++] = index;
}

// Reads modlist.txt from the user folder, or the app folder if there isn't
// one there. Listed mods go into the load order first. Returns false if
// neither file exists.
bool ReadModList ( bool *placed )
{
    char filename [SIZE_APP_PATH];
    FILE *file = NULL;

    const char *bases [] = { app->userpath, app->path };
    for ( int b = 0; b < 2 && !file; ++b ) {
        int len = snprintf ( filename, sizeof ( filename ), "%s%s/%s", bases[b], MODS_DIRNAME, MODLIST_FILENAME );
        if ( len < 0 || len >= (int) sizeof ( filename ) ) continue;
        file = fopen ( filename, "r" );
    }
    if ( !file ) return false;

    printf ( "ModLoader: using load order from %s\n", filename );

    char line [1024];
    int lineNumber = 0;

    while ( fgets ( line, sizeof ( line ), file ) ) {
        ++lineNumber;

        char *comment = strchr ( line, '#' );
        if ( comment ) *comment = '\0';

        char *text = Trim ( line );
        if ( *text == '\0' ) continue;

        bool disable = false;
        if ( *text == '-' ) {
            disable = true;
            text = Trim ( text + 1 );
        }

        int index = FindModByFolder ( text );
        if ( index == -1 ) {
            printf ( "ModLoader: %s:%d: no mod folder called '%s'\n", filename, lineNumber, text );
            continue;
        }
        if ( placed[index] ) {
            printf ( "ModLoader: %s:%d: '%s' is listed more than once\n", filename, lineNumber, text );
            continue;
        }

        if ( disable ) allMods[index].enabled = false;
        AddToLoadOrder ( index, placed );
    }

    fclose ( file );
    return true;
}

}

void InitialiseMods ()
{
    numAllMods = 0;
    numLoaded = 0;

    // Make sure the user mods folder exists, so it's easy to find

    char usermods [SIZE_APP_PATH];
    int len = snprintf ( usermods, sizeof ( usermods ), "%s%s", app->userpath, MODS_DIRNAME );
    if ( len > 0 && len < (int) sizeof ( usermods ) )
        MakeDirectory ( usermods );

    ScanModsFolder ( app->path );
    ScanModsFolder ( app->userpath );

    for ( int i = 0; i < numAllMods; ++i )
        ReadModInfo ( allMods[i] );

    bool placed [MAX_MODS];
    for ( int i = 0; i < MAX_MODS; ++i ) placed[i] = false;

    ReadModList ( placed );

    // Everything not in modlist.txt loads afterwards, alphabetically by folder

    while ( true ) {
        int next = -1;
        for ( int i = 0; i < numAllMods; ++i )
            if ( !placed[i] && ( next == -1 || CompareNoCase ( allMods[i].folder, allMods[next].folder ) < 0 ) )
                next = i;
        if ( next == -1 ) break;
        AddToLoadOrder ( next, placed );
    }

    // Log what we found

    if ( numAllMods == 0 ) {
        printf ( "ModLoader: no mods found (put them in %s%s/ or %s%s/)\n",
                 app->path, MODS_DIRNAME, app->userpath, MODS_DIRNAME );
        return;
    }

    printf ( "ModLoader: found %d mod%s, %d enabled. Load order:\n", numAllMods, numAllMods == 1 ? "" : "s", numLoaded );
    for ( int i = 0; i < numLoaded; ++i ) {
        const ModInfo &mod = allMods[loadOrder[i]];
        printf ( "ModLoader:   %d. %s%s%s%s%s (%s)\n", i + 1, mod.name,
                 mod.version[0] ? " " : "", mod.version,
                 mod.author[0] ? " by " : "", mod.author, mod.path );
    }
    for ( int i = 0; i < numAllMods; ++i )
        if ( !allMods[i].enabled )
            printf ( "ModLoader:   disabled: %s (%s)\n", allMods[i].name, allMods[i].path );

    // Loose files in mods replace the game's own (last mod wins)

    for ( int i = 0; i < numLoaded; ++i )
        RsAddSearchPath ( allMods[loadOrder[i]].path );
}

int GetNumMods ()
{
    return numLoaded;
}

const ModInfo *GetMod ( int index )
{
    if ( index < 0 || index >= numLoaded ) return NULL;
    return &allMods[loadOrder[index]];
}

bool GetModFilePath ( int index, const char *relativePath, char *result, size_t resultSize )
{
    const ModInfo *mod = GetMod ( index );
    if ( !mod || !result || resultSize == 0 ) return false;

    int len = snprintf ( result, resultSize, "%s%s", mod->path, relativePath );
    if ( len < 0 || len >= (int) resultSize ) {
        result[0] = '\0';
        return false;
    }
    return DoesFileExist ( result );
}
