/*
    File Shredder: an example native plugin for modern-uplink.

    Adds a tool that deletes every file on a computer's file server, one at
    a time. Run it, then click any file on a file server screen.

    Build (see build.bat / build.sh) into file_shredder.dll on Windows or
    file_shredder.dylib on macOS, next to this mod's mod.txt.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "uplink_plugin.h"

static const UplinkHost *host;
static char modfolder [64];

/* Per running copy of the tool, kept with tool_set_user */
typedef struct ShredderState
{
    char ip [32];       /* Computer being shredded, empty when idle */
    int  ticks;
    int  deleted;
} ShredderState;

static ShredderState *State ( UplinkTool *tool )
{
    return (ShredderState *) host->tool_get_user ( tool );
}

static int CountFiles ( const char *ip )
{
    int count = 0, n = host->computer_num_files ( ip );
    for ( int i = 0; i < n; ++i ) {
        UplinkFileInfo file;
        if ( host->computer_file ( ip, i, &file ) ) ++count;
    }
    return count;
}

static void OnStart ( void *userdata, UplinkTool *tool )
{
    ShredderState *state = (ShredderState *) calloc ( 1, sizeof ( ShredderState ) );
    host->tool_set_user ( tool, state );
    host->tool_set_caption ( tool, "Select a file server" );
}

static void OnTarget ( void *userdata, UplinkTool *tool, const UplinkToolTarget *target )
{
    ShredderState *state = State ( tool );
    if ( !state ) return;

    if ( strcmp ( target->kind, "databank" ) != 0 || !target->ip ) {
        host->tool_set_caption ( tool, "Point me at a file server" );
        return;
    }

    snprintf ( state->ip, sizeof ( state->ip ), "%s", target->ip );
    state->ticks = 0;
    state->deleted = 0;
    host->tool_set_caption ( tool, "Shredding..." );
}

static void OnTick ( void *userdata, UplinkTool *tool, int ticks )
{
    ShredderState *state = State ( tool );
    if ( !state || !state->ip [0] ) return;

    /* Stop if the player disconnected */
    const char *connected = host->player_connected_ip ();
    if ( !connected || strcmp ( connected, state->ip ) != 0 ) {
        host->tool_set_caption ( tool, "Disconnected" );
        state->ip [0] = '\0';
        return;
    }

    /* One file every 3 seconds at V1.0 */
    state->ticks += ticks;
    if ( state->ticks < (int) ( 30 / host->tool_version ( tool ) ) ) return;
    state->ticks = 0;

    /* Find the first file still there */
    int n = host->computer_num_files ( state->ip );
    char next [64] = "";

    for ( int i = 0; i < n && !next [0]; ++i ) {
        UplinkFileInfo file;
        if ( host->computer_file ( state->ip, i, &file ) )
            snprintf ( next, sizeof ( next ), "%s", file.title );
    }

    if ( !next [0] ) {
        char caption [64];
        snprintf ( caption, sizeof ( caption ), "Done (%d shredded)", state->deleted );
        host->tool_set_progress ( tool, 1.0f );
        host->tool_set_caption ( tool, caption );
        state->ip [0] = '\0';
        return;
    }

    state->deleted += host->computer_delete_file ( state->ip, next );
    int remaining = CountFiles ( state->ip );

    char caption [64];
    snprintf ( caption, sizeof ( caption ), "%d files left", remaining );
    host->tool_set_caption ( tool, caption );
    host->tool_set_progress ( tool, (float) state->deleted / (float) ( state->deleted + remaining ) );
}

static void OnStop ( void *userdata, UplinkTool *tool )
{
    free ( State ( tool ) );
    host->tool_set_user ( tool, NULL );
}

UPLINK_PLUGIN_EXPORT int uplink_plugin_api_version ( void )
{
    return UPLINK_PLUGIN_API_VERSION;
}

UPLINK_PLUGIN_EXPORT int uplink_plugin_init ( const UplinkHost *h, const char *folder )
{
    UplinkToolCallbacks callbacks = { OnStart, OnTarget, OnTick, OnStop };

    host = h;
    snprintf ( modfolder, sizeof ( modfolder ), "%s", folder );

    host->software_define ( modfolder, "File_Shredder", UPLINK_SOFTWARE_FILEUTIL );
    host->software_clear_versions ( "File_Shredder" );
    host->software_add_version ( "File_Shredder", 1, 4000, 2,
        "FILE SHREDDER V1.0\nTYPE: software.FileUtil\n\n"
        "Deletes every file on the target file server, one at a time.\n"
        "Point it at any file on a file server screen." );
    host->software_add_version ( "File_Shredder", 2, 9000, 3,
        "FILE SHREDDER V2.0\nTYPE: software.FileUtil\n\n"
        "Deletes every file on the target file server, twice as fast as V1.0." );
    host->software_set_tool ( "File_Shredder", &callbacks, NULL, 1 );
    host->software_set_icon ( "File_Shredder", "software/del.tif" );

    host->log ( modfolder, "File Shredder registered" );
    return 1;
}

UPLINK_PLUGIN_EXPORT void uplink_plugin_shutdown ( void )
{
}
