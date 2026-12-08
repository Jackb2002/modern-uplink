// ModHost.cpp
// Loads code mods and implements the code mod API. See modhost.h and
// modapi/uplink_plugin.h.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>
#include <set>

#include "app/app.h"
#include "app/globals.h"
#include "app/modloader.h"
#include "app/modhost.h"
#include "app/modlua.h"
#include "app/modnative.h"

#include "game/game.h"
#include "game/data/data.h"
#include "game/data/softwareregistry.h"

#include "interface/taskmanager/scripttool.h"

#include "options/options.h"

#include "world/world.h"
#include "world/date.h"
#include "world/message.h"
#include "world/person.h"
#include "world/player.h"
#include "world/vlocation.h"
#include "world/company/company.h"
#include "world/company/companyuplink.h"
#include "world/company/mission.h"
#include "world/company/news.h"
#include "world/computer/computer.h"
#include "world/computer/databank.h"
#include "world/computer/logbank.h"
#include "world/generator/numbergenerator.h"
#include "world/generator/worldgenerator.h"

#include "mmgr.h"


// ============================================================================
// State

static std::vector<ModMissionType *>    s_missionTypes;
static std::vector<ScriptToolBinding *> s_toolBindings;
static std::set<std::string>            s_disabledMods;
static bool                             s_initialised = false;
static bool                             s_shutDown = false;     // All mods count as off after shutdown

// Strings returned to mods. Each host function that returns a string writes
// it here, so it stays valid until the next call of the same kind.
static char s_retName    [256];
static char s_retCompany [256];
static char s_retIP      [64];
static char s_retHandle  [64];
static char s_retDate    [64];
static char s_retLogDate [64];


// ============================================================================
// Helpers

static World *GetWorldIfRunning ()
{

    if ( !game ) return NULL;
    return game->GetWorld ();

}

static Computer *ComputerFromIP ( const char *ip )
{

    World *world = GetWorldIfRunning ();
    if ( !world || !ip ) return NULL;

    VLocation *vl = world->GetVLocation ( (char *) ip );
    if ( !vl ) return NULL;

    return vl->GetComputer ();

}

static void CopyString ( char *dest, size_t size, const char *src )
{

    if ( !src ) src = "";
    snprintf ( dest, size, "%s", src );

}


// ============================================================================
// UplinkHost implementation

static void Host_Log ( const char *modfolder, const char *message )
{

    printf ( "Mod %s: %s\n", modfolder ? modfolder : "?", message ? message : "" );

}

static int Host_RegisterMission ( const char *modfolder, const UplinkMissionType *type, void *userdata )
{

    if ( !modfolder || !type || !type->name || !*type->name || !type->generate || !type->check_complete ) {
        printf ( "Mod %s: register_mission needs a name, generate and check_complete\n", modfolder ? modfolder : "?" );
        return 0;
    }

    std::string id = std::string ( modfolder ) + ":" + type->name;
    if ( id.size () >= SIZE_MISSION_COMPLETION ) {
        printf ( "Mod %s: mission type id '%s' is too long (max %d characters)\n", modfolder, id.c_str (), SIZE_MISSION_COMPLETION - 1 );
        return 0;
    }

    // Replace an existing type with the same id (e.g. a mod reloaded)
    ModMissionType *mt = NULL;
    for ( size_t i = 0; i < s_missionTypes.size (); ++i )
        if ( s_missionTypes [i]->id == id ) mt = s_missionTypes [i];

    if ( !mt ) {
        mt = new ModMissionType ();
        s_missionTypes.push_back ( mt );
    }

    mt->id            = id;
    mt->modfolder     = modfolder;
    mt->generate      = type->generate;
    mt->checkComplete = type->check_complete;
    mt->userdata      = userdata;
    for ( int i = 0; i < UPLINK_NUM_RATINGS; ++i ) {
        int w = type->weights [i];
        mt->weights [i] = w < 0 ? 0 : ( w > 100 ? 100 : w );
    }

    printf ( "Mod %s: registered mission type %s\n", modfolder, id.c_str () );
    return 1;

}

static std::string s_currentModFolder;      // Mod whose code is being loaded, for software_define's source

static void Host_SoftwareDefine ( const char *modfolder, const char *name, int type )
{

    if ( !name || !*name ) return;
    if ( strlen ( name ) >= SIZE_DATA_TITLE ) {
        printf ( "Mod %s: software name '%s' is too long\n", modfolder ? modfolder : "?", name );
        return;
    }

    SoftwareDef *def = SoftwareRegistry::Define ( name );
    def->TYPE   = type;
    def->source = modfolder ? modfolder : "";

}

static void Host_SoftwareClearVersions ( const char *name )
{

    SoftwareRegistry::ClearVersions ( name );

}

static void Host_SoftwareAddVersion ( const char *name, int version, int cost, int size, const char *description )
{

    if ( !name || !*name ) return;
    SoftwareRegistry::AddVersion ( name, version, cost, size, description );

}

static UplinkTask *CreateScriptTool ( const char *name, float version, void *userdata )
{

    ScriptToolBinding *binding = (ScriptToolBinding *) userdata;
    if ( !binding || !IsCodeModActive ( binding->modfolder.c_str () ) ) return NULL;

    return new ScriptTool ( name, binding );

}

static void Host_SoftwareSetTool ( const char *name, const UplinkToolCallbacks *callbacks, void *userdata, int follow_mouse )
{

    if ( !name || !*name || !callbacks ) return;

    ScriptToolBinding *binding = new ScriptToolBinding ();
    binding->modfolder = s_currentModFolder;
    binding->callbacks = *callbacks;
    binding->userdata  = userdata;
    s_toolBindings.push_back ( binding );

    SoftwareRegistry::SetTaskFactory ( name, CreateScriptTool, binding, follow_mouse != 0 );

}

static void Host_SoftwareSetIcon ( const char *name, const char *image )
{

    const SoftwareDef *def = SoftwareRegistry::Find ( name );
    if ( !def || def->createTask != CreateScriptTool || !def->userdata ) return;

    ( (ScriptToolBinding *) def->userdata )->icon = image ? image : "";

}

static float Host_ToolVersion ( UplinkTool *tool )
{

    ScriptTool *st = ScriptTool::FromHandle ( tool );
    return st ? st->version : 0.0f;

}

static const char *Host_ToolName ( UplinkTool *tool )
{

    ScriptTool *st = ScriptTool::FromHandle ( tool );
    return st ? st->GetName () : "";

}

static void Host_ToolSetProgress ( UplinkTool *tool, float progress )
{

    ScriptTool *st = ScriptTool::FromHandle ( tool );
    if ( st ) st->SetProgress ( progress );

}

static void Host_ToolSetCaption ( UplinkTool *tool, const char *caption )
{

    ScriptTool *st = ScriptTool::FromHandle ( tool );
    if ( st ) st->SetCaption ( caption );

}

static void Host_ToolFinish ( UplinkTool *tool )
{

    ScriptTool *st = ScriptTool::FromHandle ( tool );
    if ( st ) st->Finish ();

}

static void Host_ToolSetUser ( UplinkTool *tool, void *user )
{

    ScriptTool *st = ScriptTool::FromHandle ( tool );
    if ( st ) st->SetUser ( user );

}

static void *Host_ToolGetUser ( UplinkTool *tool )
{

    ScriptTool *st = ScriptTool::FromHandle ( tool );
    return st ? st->GetUser () : NULL;

}

static const char *Host_ComputerRandom ( const char *type )
{

    if ( !GetWorldIfRunning () ) return NULL;

    int TYPE = COMPUTER_TYPE_ANY;
    if ( type ) {
        if      ( strcmp ( type, "internal" ) == 0 )   TYPE = COMPUTER_TYPE_INTERNALSERVICESMACHINE;
        else if ( strcmp ( type, "mainframe" ) == 0 )  TYPE = COMPUTER_TYPE_CENTRALMAINFRAME;
        else if ( strcmp ( type, "bank" ) == 0 )       TYPE = COMPUTER_TYPE_PUBLICBANKSERVER;
        else if ( strcmp ( type, "lan" ) == 0 )        TYPE = COMPUTER_TYPE_LAN;
        else if ( strcmp ( type, "public" ) == 0 )     TYPE = COMPUTER_TYPE_PUBLICACCESSSERVER;
    }

    // Skip computers that random events must not touch (Uplink's own, etc.)
    for ( int attempt = 0; attempt < 20; ++attempt ) {
        Computer *comp = WorldGenerator::GetRandomComputer ( TYPE );
        if ( comp && comp->istargetable ) {
            CopyString ( s_retIP, sizeof ( s_retIP ), comp->ip );
            return s_retIP;
        }
    }

    return NULL;

}

static const char *Host_ComputerName ( const char *ip )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp ) return NULL;
    CopyString ( s_retName, sizeof ( s_retName ), comp->name );
    return s_retName;

}

static const char *Host_ComputerCompany ( const char *ip )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp ) return NULL;
    CopyString ( s_retCompany, sizeof ( s_retCompany ), comp->companyname );
    return s_retCompany;

}

static int Host_ComputerExists ( const char *ip )
{

    return ComputerFromIP ( ip ) != NULL;

}

static int Host_ComputerNumFiles ( const char *ip )
{

    Computer *comp = ComputerFromIP ( ip );
    return comp ? comp->databank.GetDataSize () : 0;

}

static int Host_ComputerFile ( const char *ip, int index, UplinkFileInfo *out )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp || !out ) return 0;

    Data *data = comp->databank.GetDataFile ( index );
    if ( !data ) return 0;

    out->title      = data->title;
    out->size       = data->size;
    out->encrypted  = data->encrypted;
    out->compressed = data->compressed;
    return 1;

}

static int Host_ComputerHasFile ( const char *ip, const char *title )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp || !title ) return 0;
    return comp->databank.GetData ( (char *) title ) != NULL;

}

static int Host_ComputerAddFile ( const char *ip, const char *title, int size, int encrypted )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp || !title || !*title || strlen ( title ) >= SIZE_DATA_TITLE ) return 0;
    if ( size < 1 ) size = 1;

    Data *data = new Data ();
    data->SetTitle ( (char *) title );
    data->SetDetails ( DATATYPE_DATA, size, encrypted, 0 );

    if ( comp->databank.FindValidPlacement ( data ) == -1 )
        comp->databank.SetSize ( comp->databank.GetSize () + data->size + 2 );

    comp->databank.InsertData ( data );
    return 1;

}

static int Host_ComputerDeleteFile ( const char *ip, const char *title )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp || !title ) return 0;

    int deleted = 0;
    for ( int i = comp->databank.GetDataSize () - 1; i >= 0; --i ) {
        Data *data = comp->databank.GetDataFile ( i );
        if ( data && strcmp ( data->title, title ) == 0 ) {
            comp->databank.RemoveDataFile ( i );
            ++deleted;
        }
    }

    return deleted;

}

static int Host_ComputerNumLogs ( const char *ip )
{

    Computer *comp = ComputerFromIP ( ip );
    return comp ? comp->logbank.logs.Size () : 0;

}

static int Host_ComputerLog ( const char *ip, int index, UplinkLogInfo *out )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp || !out ) return 0;
    if ( !comp->logbank.logs.ValidIndex ( index ) ) return 0;

    AccessLog *log = comp->logbank.logs.GetData ( index );
    if ( !log ) return 0;

    CopyString ( s_retLogDate, sizeof ( s_retLogDate ), log->date.GetShortString () );

    out->date       = s_retLogDate;
    out->from_ip    = log->fromip;
    out->from_name  = log->fromname;
    out->text       = log->data1 ? log->data1 : "";
    out->type       = log->TYPE;
    out->suspicious = log->SUSPICIOUS;
    return 1;

}

static int Host_ComputerDeleteLog ( const char *ip, int index )
{

    Computer *comp = ComputerFromIP ( ip );
    if ( !comp || !comp->logbank.logs.ValidIndex ( index ) ) return 0;

    AccessLog *log = comp->logbank.logs.GetData ( index );
    if ( !log || log->TYPE == LOG_TYPE_DELETED ) return 0;

    // Same as Log_Deleter V1: keep the date, leave a "deleted" marker
    Date logdate;
    logdate.SetDate ( &log->date );

    delete log;
    comp->logbank.logs.RemoveData ( index );

    AccessLog *marker = new AccessLog ();
    marker->SetProperties ( &logdate, "Unknown", " ", LOG_NOTSUSPICIOUS, LOG_TYPE_DELETED );
    comp->logbank.logs.PutData ( marker, index );

    return 1;

}

static const char *Host_PlayerHandle ()
{

    World *world = GetWorldIfRunning ();
    if ( !world ) return NULL;
    CopyString ( s_retHandle, sizeof ( s_retHandle ), world->GetPlayer ()->handle );
    return s_retHandle;

}

static const char *Host_PlayerConnectedIP ()
{

    World *world = GetWorldIfRunning ();
    if ( !world ) return NULL;

    Player *player = world->GetPlayer ();
    if ( !player->IsConnected () || !player->GetRemoteHost () ) return NULL;

    CopyString ( s_retIP, sizeof ( s_retIP ), player->GetRemoteHost ()->ip );
    return s_retIP;

}

static int Host_PlayerRating ()
{

    World *world = GetWorldIfRunning ();
    return world ? world->GetPlayer ()->rating.uplinkrating : 0;

}

static int Host_PlayerBalance ()
{

    World *world = GetWorldIfRunning ();
    return world ? world->GetPlayer ()->GetBalance () : 0;

}

static void Host_NewsPost ( const char *headline, const char *details )
{

    World *world = GetWorldIfRunning ();
    if ( !world || !headline ) return;

    CompanyUplink *cu = (CompanyUplink *) world->GetCompany ( "Uplink" );
    if ( !cu ) return;

    News *news = new News ();
    news->SetHeadline ( (char *) headline );
    news->SetDetails ( (char *) ( details ? details : headline ) );
    cu->CreateNews ( news );

}

static void Host_EmailPlayer ( const char *from, const char *subject, const char *body )
{

    World *world = GetWorldIfRunning ();
    if ( !world ) return;

    Message *msg = new Message ();
    msg->SetTo ( "PLAYER" );
    msg->SetFrom ( (char *) ( from ? from : "internal@Uplink.net" ) );
    msg->SetSubject ( (char *) ( subject ? subject : "" ) );
    msg->SetBody ( (char *) ( body ? body : "" ) );
    msg->Send ();

}

static int Host_Random ( int min, int max )
{

    if ( max < min ) { int t = min; min = max; max = t; }
    return min + NumberGenerator::RandomNumber ( max - min + 1 );

}

static const char *Host_RandomCompany ()
{

    if ( !GetWorldIfRunning () ) return NULL;

    Company *company = WorldGenerator::GetRandomCompany ();
    if ( !company ) return NULL;
    CopyString ( s_retCompany, sizeof ( s_retCompany ), company->name );
    return s_retCompany;

}

static const char *Host_GameDate ()
{

    World *world = GetWorldIfRunning ();
    if ( !world ) return NULL;
    CopyString ( s_retDate, sizeof ( s_retDate ), world->date.GetLongString () );
    return s_retDate;

}


static UplinkHost s_host;

static void BuildHost ()
{

    memset ( &s_host, 0, sizeof ( s_host ) );

    s_host.api_version              = UPLINK_PLUGIN_API_VERSION;
    s_host.game_version             = VERSION_NUMBER;
    s_host.log                      = Host_Log;

    s_host.register_mission         = Host_RegisterMission;
    s_host.software_define          = Host_SoftwareDefine;
    s_host.software_clear_versions  = Host_SoftwareClearVersions;
    s_host.software_add_version     = Host_SoftwareAddVersion;
    s_host.software_set_tool        = Host_SoftwareSetTool;
    s_host.software_set_icon        = Host_SoftwareSetIcon;

    s_host.tool_version             = Host_ToolVersion;
    s_host.tool_name                = Host_ToolName;
    s_host.tool_set_progress        = Host_ToolSetProgress;
    s_host.tool_set_caption         = Host_ToolSetCaption;
    s_host.tool_finish              = Host_ToolFinish;
    s_host.tool_set_user            = Host_ToolSetUser;
    s_host.tool_get_user            = Host_ToolGetUser;

    s_host.computer_random          = Host_ComputerRandom;
    s_host.computer_name            = Host_ComputerName;
    s_host.computer_company         = Host_ComputerCompany;
    s_host.computer_exists          = Host_ComputerExists;
    s_host.computer_num_files       = Host_ComputerNumFiles;
    s_host.computer_file            = Host_ComputerFile;
    s_host.computer_has_file        = Host_ComputerHasFile;
    s_host.computer_add_file        = Host_ComputerAddFile;
    s_host.computer_delete_file     = Host_ComputerDeleteFile;
    s_host.computer_num_logs        = Host_ComputerNumLogs;
    s_host.computer_log             = Host_ComputerLog;
    s_host.computer_delete_log      = Host_ComputerDeleteLog;

    s_host.player_handle            = Host_PlayerHandle;
    s_host.player_connected_ip      = Host_PlayerConnectedIP;
    s_host.player_rating            = Host_PlayerRating;
    s_host.player_balance           = Host_PlayerBalance;

    s_host.news_post                = Host_NewsPost;
    s_host.email_player             = Host_EmailPlayer;

    s_host.random                   = Host_Random;
    s_host.random_company           = Host_RandomCompany;
    s_host.game_date                = Host_GameDate;

}

const UplinkHost *GetModHost ()
{

    return &s_host;

}


// ============================================================================
// mod.txt keys used by code mods

static void ReadCodeModKeys ( const ModInfo *mod, int *api, char *plugin, size_t pluginsize )
{

    *api = 0;
    plugin [0] = '\0';

    char filename [SIZE_APP_PATH + 16];
    snprintf ( filename, sizeof ( filename ), "%s%s", mod->path, MODINFO_FILENAME );

    FILE *file = fopen ( filename, "rt" );
    if ( !file ) return;

    char line [512];
    while ( fgets ( line, sizeof ( line ), file ) ) {

        char *hash = strchr ( line, '#' );
        if ( hash ) *hash = '\0';

        char *equals = strchr ( line, '=' );
        if ( !equals ) continue;
        *equals = '\0';

        char key [64], value [256];
        if ( sscanf ( line, " %63s", key ) != 1 ) continue;
        if ( sscanf ( equals + 1, " %255s", value ) != 1 ) continue;

        if      ( strcmp ( key, "api" ) == 0 )      *api = atoi ( value );
        else if ( strcmp ( key, "plugin" ) == 0 )   snprintf ( plugin, pluginsize, "%s", value );

    }

    fclose ( file );

}


// ============================================================================
// Loading

void InitialiseCodeMods ()
{

    if ( s_initialised ) return;
    s_initialised = true;

    BuildHost ();

    bool allowNative = app->GetOptions ()->GetOption ( "game_nativemods" ) &&
                       app->GetOptions ()->IsOptionEqualTo ( "game_nativemods", 1 );

    int loaded = 0;

    for ( int i = 0; i < GetNumMods (); ++i ) {

        const ModInfo *mod = GetMod ( i );
        if ( !mod ) continue;

        int api;
        char plugin [128];
        ReadCodeModKeys ( mod, &api, plugin, sizeof ( plugin ) );

        char luapath [SIZE_APP_PATH];
        bool hasLua = GetModFilePath ( i, "main.lua", luapath, sizeof ( luapath ) );
        bool hasPlugin = plugin [0] != '\0';

        if ( !hasLua && !hasPlugin ) continue;

        if ( api > UPLINK_PLUGIN_API_VERSION ) {
            printf ( "Mod %s: needs code mod API %d, this game has %d. Not loading its code.\n",
                     mod->folder, api, UPLINK_PLUGIN_API_VERSION );
            continue;
        }

        s_currentModFolder = mod->folder;

        if ( hasLua ) {
            if ( ModLua_LoadMod ( mod->folder, mod->path, luapath ) ) ++loaded;
        }

        if ( hasPlugin && IsCodeModActive ( mod->folder ) ) {
            if ( !allowNative )
                printf ( "Mod %s: has a native plugin, but game_nativemods is 0, so it was not loaded\n", mod->folder );
            else if ( ModNative_LoadPlugin ( mod->folder, mod->path, plugin ) )
                ++loaded;
        }

        s_currentModFolder.clear ();

    }

    printf ( "ModHost: %d code mod part(s) loaded, %d mission type(s), %d tool(s) from mods\n",
             loaded, (int) s_missionTypes.size (), (int) s_toolBindings.size () );

}

void ShutdownCodeMods ()
{

    if ( !s_initialised ) return;

    s_shutDown = true;

    ModNative_Shutdown ();
    ModLua_Shutdown ();

    for ( size_t i = 0; i < s_missionTypes.size (); ++i ) delete s_missionTypes [i];
    s_missionTypes.clear ();

    // Tool bindings stay allocated: the software registry may still point
    // at them until the process exits.

    s_initialised = false;

}

void DisableCodeMod ( const char *modfolder, const char *reason )
{

    if ( !modfolder ) return;

    if ( s_disabledMods.insert ( modfolder ).second )
        printf ( "Mod %s: turned off for this session: %s\n", modfolder, reason ? reason : "error" );

}

bool IsCodeModActive ( const char *modfolder )
{

    return modfolder && !s_shutDown && s_disabledMods.find ( modfolder ) == s_disabledMods.end ();

}


// ============================================================================
// Mission types

int ModMissionTypeCount ()
{

    return (int) s_missionTypes.size ();

}

const ModMissionType *GetModMissionType ( int index )
{

    if ( index < 0 || index >= (int) s_missionTypes.size () ) return NULL;
    const ModMissionType *mt = s_missionTypes [index];
    return IsCodeModActive ( mt->modfolder.c_str () ) ? mt : NULL;

}

const ModMissionType *FindModMissionType ( const char *id )
{

    if ( !id ) return NULL;

    for ( size_t i = 0; i < s_missionTypes.size (); ++i )
        if ( s_missionTypes [i]->id == id )
            return IsCodeModActive ( s_missionTypes [i]->modfolder.c_str () ) ? s_missionTypes [i] : NULL;

    return NULL;

}

void ModMissionSetData ( Mission *mission, const char *data )
{

    UplinkAssert ( mission );

    char *slots [4] = { mission->completionB, mission->completionC, mission->completionD, mission->completionE };
    const size_t chunk = SIZE_MISSION_COMPLETION - 1;

    size_t len = data ? strlen ( data ) : 0;
    if ( len > 4 * chunk ) len = 4 * chunk;

    for ( int i = 0; i < 4; ++i ) {
        size_t start = i * chunk;
        size_t n = start < len ? ( len - start < chunk ? len - start : chunk ) : 0;
        if ( n ) memcpy ( slots [i], data + start, n );
        slots [i][n] = '\0';
    }

}

void ModMissionGetData ( Mission *mission, char *result, size_t resultsize )
{

    UplinkAssert ( mission );
    UplinkAssert ( result );

    snprintf ( result, resultsize, "%s%s%s%s",
                     mission->completionB, mission->completionC, mission->completionD, mission->completionE );

}
