// ModLua.cpp
// Lua code mods. See modlua.h, modapi/uplink_plugin.h and MODDING.md.
//
// A note on errors: Lua is compiled as C, so a Lua error is a longjmp. Any
// code that can raise one (calling into the script, reading its tables)
// runs inside a protected C function ("worker") started with lua_pcall.
// Workers keep no C++ objects with destructors on their own stack; anything
// they produce goes into a context struct owned by the caller.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

#include "app/app.h"
#include "app/globals.h"
#include "app/modhost.h"
#include "app/modlua.h"

#include "modapi/uplink_plugin.h"

#include "mmgr.h"


// Limits per mod. A script call that runs more than this many VM
// instructions is stopped (roughly a tenth of a second).
#define MODLUA_INSTRUCTION_BUDGET   10000000
#define MODLUA_HOOK_INTERVAL        10000
#define MODLUA_MEMORY_LIMIT         ( 64 * 1024 * 1024 )


struct LuaMod
{
    std::string folder;
    std::string path;           // Mod folder, ending in '/'
    lua_State  *L;
    bool        active;
    long        instructions;   // Used by the hook during one call
    size_t      memory;         // Bytes currently allocated by this state
};

// Ties a registered callback (a mission type or a tool) to its mod and to
// the Lua table that defined it (kept in the registry by reference).
struct LuaBinding
{
    LuaMod *mod;
    int     ref;
};

static std::vector<LuaMod *>     s_mods;
static std::vector<LuaBinding *> s_bindings;

static const UplinkHost *Host () { return GetModHost (); }


// ============================================================================
// State helpers

static LuaMod *GetLuaMod ( lua_State *L )
{

    void *ud = NULL;
    lua_getallocf ( L, &ud );
    return (LuaMod *) ud;

}

static void *LimitedAlloc ( void *ud, void *ptr, size_t osize, size_t nsize )
{

    LuaMod *mod = (LuaMod *) ud;
    size_t old = ptr ? osize : 0;

    if ( nsize == 0 ) {
        mod->memory -= old;
        free ( ptr );
        return NULL;
    }

    if ( nsize > old && mod->memory + ( nsize - old ) > MODLUA_MEMORY_LIMIT )
        return NULL;                                    // Lua raises "not enough memory"

    void *result = realloc ( ptr, nsize );
    if ( result ) mod->memory = mod->memory - old + nsize;
    return result;

}

static void InstructionHook ( lua_State *L, lua_Debug *ar )
{

    LuaMod *mod = GetLuaMod ( L );
    mod->instructions += MODLUA_HOOK_INTERVAL;
    if ( mod->instructions > MODLUA_INSTRUCTION_BUDGET )
        luaL_error ( L, "script ran for too long without returning" );

}

static int Traceback ( lua_State *L )
{

    const char *msg = lua_tostring ( L, 1 );
    luaL_traceback ( L, L, msg ? msg : "(error object is not a string)", 1 );
    return 1;

}

static void ReportError ( LuaMod *mod, const char *where, const char *message )
{

    char reason [1024];
    snprintf ( reason, sizeof ( reason ), "Lua error in %s: %s", where, message ? message : "unknown error" );
    DisableCodeMod ( mod->folder.c_str (), reason );
    mod->active = false;

}

// Calls a protected worker with one light userdata argument. Returns true if
// it ran without errors; otherwise reports the error and turns the mod off.
static bool RunProtected ( LuaMod *mod, lua_CFunction worker, void *context, const char *where )
{

    if ( !mod->active ) return false;

    lua_State *L = mod->L;
    int top = lua_gettop ( L );

    lua_pushcfunction ( L, Traceback );
    lua_pushcfunction ( L, worker );
    lua_pushlightuserdata ( L, context );

    mod->instructions = 0;
    int status = lua_pcall ( L, 1, 0, top + 1 );

    bool ok = ( status == LUA_OK );
    if ( !ok ) ReportError ( mod, where, lua_tostring ( L, -1 ) );

    lua_settop ( L, top );
    return ok;

}

// Pushes field 'name' of the binding's definition table
static void PushBindingField ( lua_State *L, LuaBinding *binding, const char *name )
{

    lua_rawgeti ( L, LUA_REGISTRYINDEX, binding->ref );
    lua_getfield ( L, -1, name );
    lua_remove ( L, -2 );

}

static const char *OptString ( lua_State *L, int index, const char *field )
{

    lua_getfield ( L, index, field );
    const char *result = lua_isstring ( L, -1 ) ? lua_tostring ( L, -1 ) : NULL;
    lua_pop ( L, 1 );           // The string stays alive: it's still in the table
    return result;

}

static int OptInt ( lua_State *L, int index, const char *field, int def )
{

    lua_getfield ( L, index, field );
    int result = lua_isnumber ( L, -1 ) ? (int) lua_tointeger ( L, -1 ) : def;
    if ( lua_isnumber ( L, -1 ) && !lua_isinteger ( L, -1 ) ) result = (int) lua_tonumber ( L, -1 );
    lua_pop ( L, 1 );
    return result;

}

static bool OptBool ( lua_State *L, int index, const char *field, bool def )
{

    lua_getfield ( L, index, field );
    bool result = lua_isnil ( L, -1 ) ? def : lua_toboolean ( L, -1 ) != 0;
    lua_pop ( L, 1 );
    return result;

}

static const char *ModFolder ( lua_State *L )
{

    return GetLuaMod ( L )->folder.c_str ();

}


// ============================================================================
// Mission data: a Lua table of simple values is stored as "k=v;k=v"

static void SerialiseData ( lua_State *L, int index, char *result, size_t size )
{

    result [0] = '\0';
    index = lua_absindex ( L, index );

    if ( lua_isstring ( L, index ) ) {
        snprintf ( result, size, "%s", lua_tostring ( L, index ) );
        return;
    }

    if ( !lua_istable ( L, index ) ) return;

    size_t used = 0;
    lua_pushnil ( L );
    while ( lua_next ( L, index ) ) {

        // Copy the key so lua_tostring can't confuse lua_next
        lua_pushvalue ( L, -2 );
        const char *k = lua_tostring ( L, -1 );
        const char *v = lua_tostring ( L, -2 );
        if ( lua_isboolean ( L, -2 ) ) v = lua_toboolean ( L, -2 ) ? "true" : "false";

        if ( k && v ) {
            if ( strpbrk ( k, ";=" ) || strpbrk ( v, ";" ) )
                luaL_error ( L, "mission data keys can't contain ';' or '=' and values can't contain ';' (key '%s')", k );
            int n = snprintf ( result + used, size - used, "%s%s=%s", used ? ";" : "", k, v );
            if ( n < 0 || (size_t) n >= size - used )
                luaL_error ( L, "mission data is longer than %d characters", (int) size - 1 );
            used += n;
        }

        lua_pop ( L, 2 );

    }

}

static void PushData ( lua_State *L, const char *data )
{

    lua_newtable ( L );
    if ( !data ) return;

    const char *p = data;
    while ( *p ) {

        const char *end = strchr ( p, ';' );
        if ( !end ) end = p + strlen ( p );

        const char *eq = (const char *) memchr ( p, '=', end - p );
        if ( eq ) {
            lua_pushlstring ( L, p, eq - p );
            lua_pushlstring ( L, eq + 1, end - eq - 1 );
            // Numbers come back as numbers
            if ( lua_stringtonumber ( L, lua_tostring ( L, -1 ) ) ) lua_remove ( L, -2 );
            lua_settable ( L, -3 );
        }

        p = *end ? end + 1 : end;

    }

}


// ============================================================================
// Missions

struct GenerateContext
{
    LuaBinding        *binding;
    const char        *employer;
    UplinkMissionSpec *out;
    int                result;
};

// Strings handed back to the game live here until the next generate call
static std::string s_genStrings [6];
static std::string s_genLinks [UPLINK_MAX_MISSION_LINKS];
static char        s_genData [UPLINK_MAX_MISSION_DATA + 1];

static void KeepString ( std::string &store, const char *value, const char **out )
{

    if ( value ) { store = value; *out = store.c_str (); }
    else *out = NULL;

}

static int GenerateWorker ( lua_State *L )
{

    GenerateContext *ctx = (GenerateContext *) lua_touserdata ( L, 1 );

    PushBindingField ( L, ctx->binding, "generate" );
    lua_pushstring ( L, ctx->employer );
    lua_call ( L, 1, 1 );

    if ( !lua_istable ( L, -1 ) ) { ctx->result = 0; return 0; }
    int t = lua_gettop ( L );

    UplinkMissionSpec *out = ctx->out;
    KeepString ( s_genStrings [0], OptString ( L, t, "description" ),       &out->description );
    KeepString ( s_genStrings [1], OptString ( L, t, "details" ),           &out->details );
    KeepString ( s_genStrings [2], OptString ( L, t, "fulldetails" ),       &out->fulldetails );
    KeepString ( s_genStrings [3], OptString ( L, t, "why_so_much_money" ), &out->why_so_much_money );
    KeepString ( s_genStrings [4], OptString ( L, t, "how_secure" ),        &out->how_secure );
    KeepString ( s_genStrings [5], OptString ( L, t, "who_is_the_target" ), &out->who_is_the_target );

    out->payment       = OptInt ( L, t, "payment", 0 );
    out->difficulty    = OptInt ( L, t, "difficulty", 0 );
    out->min_rating    = OptInt ( L, t, "min_rating", 0 );
    out->accept_rating = OptInt ( L, t, "accept_rating", 0 );

    out->num_links = 0;
    lua_getfield ( L, t, "links" );
    if ( lua_istable ( L, -1 ) ) {
        int n = (int) luaL_len ( L, -1 );
        for ( int i = 1; i <= n && out->num_links < UPLINK_MAX_MISSION_LINKS; ++i ) {
            lua_rawgeti ( L, -1, i );
            if ( lua_isstring ( L, -1 ) ) {
                s_genLinks [out->num_links] = lua_tostring ( L, -1 );
                out->links [out->num_links] = s_genLinks [out->num_links].c_str ();
                ++out->num_links;
            }
            lua_pop ( L, 1 );
        }
    }
    lua_pop ( L, 1 );

    lua_getfield ( L, t, "data" );
    SerialiseData ( L, -1, s_genData, sizeof ( s_genData ) );
    lua_pop ( L, 1 );
    out->data = s_genData;

    if ( !out->description || !out->fulldetails )
        luaL_error ( L, "generate must return a table with description and fulldetails" );

    ctx->result = 1;
    return 0;

}

static int MissionGenerateTrampoline ( void *userdata, const char *employer, UplinkMissionSpec *out )
{

    LuaBinding *binding = (LuaBinding *) userdata;

    GenerateContext ctx;
    ctx.binding  = binding;
    ctx.employer = employer;
    ctx.out      = out;
    ctx.result   = 0;

    if ( !RunProtected ( binding->mod, GenerateWorker, &ctx, "mission generate" ) ) return 0;
    return ctx.result;

}

struct CheckContext
{
    LuaBinding              *binding;
    const UplinkMissionInfo *mission;
    const UplinkReplyInfo   *reply;
    char                    *reason;
    int                      reasonsize;
    int                      result;
};

static int CheckWorker ( lua_State *L )
{

    CheckContext *ctx = (CheckContext *) lua_touserdata ( L, 1 );

    PushBindingField ( L, ctx->binding, "check" );

    lua_newtable ( L );
    lua_pushstring ( L, ctx->mission->type_id );    lua_setfield ( L, -2, "type" );
    lua_pushstring ( L, ctx->mission->employer );   lua_setfield ( L, -2, "employer" );
    lua_pushstring ( L, ctx->mission->contact );    lua_setfield ( L, -2, "contact" );
    lua_pushinteger ( L, ctx->mission->payment );   lua_setfield ( L, -2, "payment" );
    lua_pushinteger ( L, ctx->mission->difficulty );lua_setfield ( L, -2, "difficulty" );
    PushData ( L, ctx->mission->data );             lua_setfield ( L, -2, "data" );

    lua_newtable ( L );
    lua_pushstring ( L, ctx->reply->from );         lua_setfield ( L, -2, "from" );
    lua_pushstring ( L, ctx->reply->subject );      lua_setfield ( L, -2, "subject" );
    lua_pushstring ( L, ctx->reply->body );         lua_setfield ( L, -2, "body" );
    if ( ctx->reply->attachment_title ) {
        lua_newtable ( L );
        lua_pushstring ( L, ctx->reply->attachment_title );        lua_setfield ( L, -2, "title" );
        lua_pushinteger ( L, ctx->reply->attachment_encrypted );   lua_setfield ( L, -2, "encrypted" );
        lua_pushinteger ( L, ctx->reply->attachment_compressed );  lua_setfield ( L, -2, "compressed" );
        lua_setfield ( L, -2, "attachment" );
    }

    lua_call ( L, 2, 2 );

    ctx->result = lua_toboolean ( L, -2 ) ? 1 : 0;
    if ( !ctx->result && lua_isstring ( L, -1 ) )
        snprintf ( ctx->reason, ctx->reasonsize, "%s", lua_tostring ( L, -1 ) );

    return 0;

}

static int MissionCheckTrampoline ( void *userdata, const UplinkMissionInfo *mission,
                                    const UplinkReplyInfo *reply, char *reason, int reasonsize )
{

    LuaBinding *binding = (LuaBinding *) userdata;

    CheckContext ctx;
    ctx.binding    = binding;
    ctx.mission    = mission;
    ctx.reply      = reply;
    ctx.reason     = reason;
    ctx.reasonsize = reasonsize;
    ctx.result     = 0;

    if ( !RunProtected ( binding->mod, CheckWorker, &ctx, "mission check" ) ) return 0;
    return ctx.result;

}

static LuaBinding *NewBinding ( lua_State *L, int tableindex )
{

    LuaBinding *binding = new LuaBinding ();
    binding->mod = GetLuaMod ( L );
    lua_pushvalue ( L, tableindex );
    binding->ref = luaL_ref ( L, LUA_REGISTRYINDEX );
    s_bindings.push_back ( binding );
    return binding;

}

// uplink.missions.register { name=, weight=, min_rating=, max_rating=, weights=, generate=, check= }
static int L_MissionsRegister ( lua_State *L )
{

    luaL_checktype ( L, 1, LUA_TTABLE );

    const char *name = OptString ( L, 1, "name" );
    if ( !name ) return luaL_error ( L, "missions.register needs a name" );

    lua_getfield ( L, 1, "generate" );
    lua_getfield ( L, 1, "check" );
    if ( !lua_isfunction ( L, -2 ) || !lua_isfunction ( L, -1 ) )
        return luaL_error ( L, "missions.register needs generate and check functions" );
    lua_pop ( L, 2 );

    UplinkMissionType type;
    memset ( &type, 0, sizeof ( type ) );
    type.name = name;

    // Either a weights table indexed by rating, or one weight for a range
    lua_getfield ( L, 1, "weights" );
    if ( lua_istable ( L, -1 ) ) {
        for ( int r = 0; r < UPLINK_NUM_RATINGS; ++r ) {
            lua_geti ( L, -1, r );
            type.weights [r] = lua_isnumber ( L, -1 ) ? (int) lua_tonumber ( L, -1 ) : 0;
            lua_pop ( L, 1 );
        }
    }
    else {
        int weight = OptInt ( L, 1, "weight", 5 );
        int minr   = OptInt ( L, 1, "min_rating", 0 );
        int maxr   = OptInt ( L, 1, "max_rating", UPLINK_NUM_RATINGS - 1 );
        for ( int r = 0; r < UPLINK_NUM_RATINGS; ++r )
            type.weights [r] = ( r >= minr && r <= maxr ) ? weight : 0;
    }
    lua_pop ( L, 1 );

    type.generate       = MissionGenerateTrampoline;
    type.check_complete = MissionCheckTrampoline;

    LuaBinding *binding = NewBinding ( L, 1 );
    if ( !Host ()->register_mission ( ModFolder ( L ), &type, binding ) )
        return luaL_error ( L, "could not register mission type '%s' (see debug.log)", name );

    return 0;

}


// ============================================================================
// Tools

static const char *TOOLS_KEY = "uplink.tools";      // Registry table: handle -> tool table

struct ToolContext
{
    LuaBinding             *binding;
    UplinkTool             *tool;
    const char             *callback;
    const UplinkToolTarget *target;
    int                     ticks;
};

static UplinkTool *CheckTool ( lua_State *L, int index )
{

    luaL_checktype ( L, index, LUA_TTABLE );
    lua_getfield ( L, index, "__handle" );
    UplinkTool *tool = (UplinkTool *) lua_touserdata ( L, -1 );
    lua_pop ( L, 1 );

    // Only tools that are still running are in the registry table
    lua_getfield ( L, LUA_REGISTRYINDEX, TOOLS_KEY );
    lua_rawgetp ( L, -1, tool );
    bool alive = tool && !lua_isnil ( L, -1 );
    lua_pop ( L, 2 );

    if ( !alive ) luaL_error ( L, "this tool has already closed" );
    return tool;

}

static int L_ToolSetProgress ( lua_State *L ) { Host ()->tool_set_progress ( CheckTool ( L, 1 ), (float) luaL_checknumber ( L, 2 ) ); return 0; }
static int L_ToolSetCaption  ( lua_State *L ) { Host ()->tool_set_caption ( CheckTool ( L, 1 ), luaL_checkstring ( L, 2 ) ); return 0; }
static int L_ToolFinish      ( lua_State *L ) { Host ()->tool_finish ( CheckTool ( L, 1 ) ); return 0; }

// Pushes the Lua table for a running tool, creating it on first use
static void PushToolTable ( lua_State *L, UplinkTool *tool )
{

    lua_getfield ( L, LUA_REGISTRYINDEX, TOOLS_KEY );
    lua_rawgetp ( L, -1, tool );

    if ( lua_isnil ( L, -1 ) ) {

        lua_pop ( L, 1 );
        lua_newtable ( L );

        lua_pushlightuserdata ( L, tool );                        lua_setfield ( L, -2, "__handle" );
        lua_pushnumber ( L, Host ()->tool_version ( tool ) );     lua_setfield ( L, -2, "version" );
        lua_pushstring ( L, Host ()->tool_name ( tool ) );        lua_setfield ( L, -2, "name" );
        lua_pushcfunction ( L, L_ToolSetProgress );               lua_setfield ( L, -2, "set_progress" );
        lua_pushcfunction ( L, L_ToolSetCaption );                lua_setfield ( L, -2, "set_caption" );
        lua_pushcfunction ( L, L_ToolFinish );                    lua_setfield ( L, -2, "finish" );

        lua_pushvalue ( L, -1 );
        lua_rawsetp ( L, -3, tool );

    }

    lua_remove ( L, -2 );

}

static int ToolWorker ( lua_State *L )
{

    ToolContext *ctx = (ToolContext *) lua_touserdata ( L, 1 );

    PushToolTable ( L, ctx->tool );
    int tooltable = lua_gettop ( L );

    PushBindingField ( L, ctx->binding, ctx->callback );

    if ( lua_isfunction ( L, -1 ) ) {

        lua_pushvalue ( L, tooltable );
        int nargs = 1;

        if ( ctx->target ) {
            lua_newtable ( L );
            lua_pushstring ( L, ctx->target->kind );    lua_setfield ( L, -2, "kind" );
            if ( ctx->target->ip ) { lua_pushstring ( L, ctx->target->ip ); lua_setfield ( L, -2, "ip" ); }
            lua_pushinteger ( L, ctx->target->index );  lua_setfield ( L, -2, "index" );
            if ( ctx->target->button ) { lua_pushstring ( L, ctx->target->button ); lua_setfield ( L, -2, "button" ); }
            ++nargs;
        }
        else if ( ctx->ticks >= 0 ) {
            lua_pushinteger ( L, ctx->ticks );
            ++nargs;
        }

        lua_call ( L, nargs, 0 );

    }

    // Forget the tool once it has stopped
    if ( strcmp ( ctx->callback, "on_stop" ) == 0 ) {
        lua_getfield ( L, LUA_REGISTRYINDEX, TOOLS_KEY );
        lua_pushnil ( L );
        lua_rawsetp ( L, -2, ctx->tool );
    }

    return 0;

}

static void RunToolCallback ( void *userdata, UplinkTool *tool, const char *callback,
                              const UplinkToolTarget *target, int ticks )
{

    LuaBinding *binding = (LuaBinding *) userdata;
    if ( !binding->mod->active ) {
        if ( strcmp ( callback, "on_stop" ) != 0 ) Host ()->tool_finish ( tool );
        return;
    }

    ToolContext ctx;
    ctx.binding  = binding;
    ctx.tool     = tool;
    ctx.callback = callback;
    ctx.target   = target;
    ctx.ticks    = ticks;

    char where [128];
    snprintf ( where, sizeof ( where ), "%s.%s", Host ()->tool_name ( tool ), callback );

    if ( !RunProtected ( binding->mod, ToolWorker, &ctx, where ) && strcmp ( callback, "on_stop" ) != 0 )
        Host ()->tool_finish ( tool );

}

static void ToolOnStart  ( void *ud, UplinkTool *tool )                          { RunToolCallback ( ud, tool, "on_start", NULL, -1 ); }
static void ToolOnTarget ( void *ud, UplinkTool *tool, const UplinkToolTarget *t ) { RunToolCallback ( ud, tool, "on_target", t, -1 ); }
static void ToolOnTick   ( void *ud, UplinkTool *tool, int ticks )               { RunToolCallback ( ud, tool, "on_tick", NULL, ticks ); }
static void ToolOnStop   ( void *ud, UplinkTool *tool )                          { RunToolCallback ( ud, tool, "on_stop", NULL, -1 ); }

static int SoftwareTypeFromName ( lua_State *L, int index )
{

    if ( lua_isnumber ( L, index ) ) return (int) lua_tointeger ( L, index );

    const char *name = lua_tostring ( L, index );
    if ( !name )                                return UPLINK_SOFTWARE_OTHER;
    if ( strcmp ( name, "fileutil" ) == 0 )     return UPLINK_SOFTWARE_FILEUTIL;
    if ( strcmp ( name, "driver" ) == 0 )       return UPLINK_SOFTWARE_HWDRIVER;
    if ( strcmp ( name, "security" ) == 0 )     return UPLINK_SOFTWARE_SECURITY;
    if ( strcmp ( name, "cracker" ) == 0 )      return UPLINK_SOFTWARE_CRACKERS;
    if ( strcmp ( name, "bypasser" ) == 0 )     return UPLINK_SOFTWARE_BYPASSER;
    if ( strcmp ( name, "lan" ) == 0 )          return UPLINK_SOFTWARE_LANTOOL;
    if ( strcmp ( name, "other" ) == 0 )        return UPLINK_SOFTWARE_OTHER;

    luaL_error ( L, "unknown software type '%s' (use fileutil, driver, security, cracker, bypasser, lan or other)", name );
    return UPLINK_SOFTWARE_OTHER;

}

// uplink.software.define { name=, type=, versions={...}, icon=, follow_mouse=,
//                          on_start=, on_target=, on_tick=, on_stop= }
static int L_SoftwareDefine ( lua_State *L )
{

    luaL_checktype ( L, 1, LUA_TTABLE );

    const char *name = OptString ( L, 1, "name" );
    if ( !name ) return luaL_error ( L, "software.define needs a name" );

    lua_getfield ( L, 1, "type" );
    int type = SoftwareTypeFromName ( L, -1 );
    lua_pop ( L, 1 );

    Host ()->software_define ( ModFolder ( L ), name, type );

    lua_getfield ( L, 1, "versions" );
    if ( lua_istable ( L, -1 ) ) {

        Host ()->software_clear_versions ( name );

        int n = (int) luaL_len ( L, -1 );
        for ( int i = 1; i <= n; ++i ) {
            lua_rawgeti ( L, -1, i );
            if ( !lua_istable ( L, -1 ) ) return luaL_error ( L, "versions[%d] must be a table", i );
            int v = lua_gettop ( L );
            Host ()->software_add_version ( name,
                                            OptInt ( L, v, "version", i ),
                                            OptInt ( L, v, "cost", 1000 ),
                                            OptInt ( L, v, "size", 1 ),
                                            OptString ( L, v, "description" ) );
            lua_pop ( L, 1 );
        }

    }
    lua_pop ( L, 1 );

    // Runnable if any callback is given
    bool runnable = false;
    const char *callbacks [] = { "on_start", "on_target", "on_tick", "on_stop" };
    for ( int i = 0; i < 4; ++i ) {
        lua_getfield ( L, 1, callbacks [i] );
        if ( lua_isfunction ( L, -1 ) ) runnable = true;
        lua_pop ( L, 1 );
    }

    if ( runnable ) {

        UplinkToolCallbacks cb;
        cb.on_start  = ToolOnStart;
        cb.on_target = ToolOnTarget;
        cb.on_tick   = ToolOnTick;
        cb.on_stop   = ToolOnStop;

        LuaBinding *binding = NewBinding ( L, 1 );
        Host ()->software_set_tool ( name, &cb, binding, OptBool ( L, 1, "follow_mouse", false ) ? 1 : 0 );

        const char *icon = OptString ( L, 1, "icon" );
        if ( icon ) Host ()->software_set_icon ( name, icon );

    }

    return 0;

}


// ============================================================================
// World, player, news, email, utilities

static int L_Log ( lua_State *L )
{

    // Joins all arguments with spaces, like print
    int n = lua_gettop ( L );      // Before buffinit, which may push a placeholder
    luaL_Buffer b;
    luaL_buffinit ( L, &b );
    for ( int i = 1; i <= n; ++i ) {
        if ( i > 1 ) luaL_addchar ( &b, ' ' );
        luaL_tolstring ( L, i, NULL );
        luaL_addvalue ( &b );
    }
    luaL_pushresult ( &b );

    Host ()->log ( ModFolder ( L ), lua_tostring ( L, -1 ) );
    return 0;

}

static void PushStringOrNil ( lua_State *L, const char *s )
{

    if ( s ) lua_pushstring ( L, s );
    else lua_pushnil ( L );

}

static int L_RandomComputer ( lua_State *L ) { PushStringOrNil ( L, Host ()->computer_random ( luaL_optstring ( L, 1, "any" ) ) ); return 1; }

static int L_Computer ( lua_State *L )
{

    const char *ip = luaL_checkstring ( L, 1 );
    if ( !Host ()->computer_exists ( ip ) ) { lua_pushnil ( L ); return 1; }

    lua_newtable ( L );
    lua_pushstring ( L, ip );                                lua_setfield ( L, -2, "ip" );
    PushStringOrNil ( L, Host ()->computer_name ( ip ) );    lua_setfield ( L, -2, "name" );
    PushStringOrNil ( L, Host ()->computer_company ( ip ) ); lua_setfield ( L, -2, "company" );
    return 1;

}

static int L_Files ( lua_State *L )
{

    const char *ip = luaL_checkstring ( L, 1 );
    lua_newtable ( L );

    int n = Host ()->computer_num_files ( ip ), count = 0;
    for ( int i = 0; i < n; ++i ) {
        UplinkFileInfo info;
        if ( !Host ()->computer_file ( ip, i, &info ) ) continue;
        lua_newtable ( L );
        lua_pushinteger ( L, i );               lua_setfield ( L, -2, "index" );
        lua_pushstring ( L, info.title );       lua_setfield ( L, -2, "title" );
        lua_pushinteger ( L, info.size );       lua_setfield ( L, -2, "size" );
        lua_pushinteger ( L, info.encrypted );  lua_setfield ( L, -2, "encrypted" );
        lua_pushinteger ( L, info.compressed ); lua_setfield ( L, -2, "compressed" );
        lua_rawseti ( L, -2, ++count );
    }

    return 1;

}

static int L_HasFile    ( lua_State *L ) { lua_pushboolean ( L, Host ()->computer_has_file ( luaL_checkstring ( L, 1 ), luaL_checkstring ( L, 2 ) ) ); return 1; }
static int L_AddFile    ( lua_State *L ) { lua_pushboolean ( L, Host ()->computer_add_file ( luaL_checkstring ( L, 1 ), luaL_checkstring ( L, 2 ),
                                                                                             (int) luaL_optinteger ( L, 3, 1 ), (int) luaL_optinteger ( L, 4, 0 ) ) ); return 1; }
static int L_DeleteFile ( lua_State *L ) { lua_pushinteger ( L, Host ()->computer_delete_file ( luaL_checkstring ( L, 1 ), luaL_checkstring ( L, 2 ) ) ); return 1; }

static int L_Logs ( lua_State *L )
{

    const char *ip = luaL_checkstring ( L, 1 );
    lua_newtable ( L );

    int n = Host ()->computer_num_logs ( ip ), count = 0;
    for ( int i = 0; i < n; ++i ) {
        UplinkLogInfo info;
        if ( !Host ()->computer_log ( ip, i, &info ) ) continue;
        lua_newtable ( L );
        lua_pushinteger ( L, i );                       lua_setfield ( L, -2, "index" );
        lua_pushstring ( L, info.date );                lua_setfield ( L, -2, "date" );
        lua_pushstring ( L, info.from_ip );             lua_setfield ( L, -2, "from_ip" );
        lua_pushstring ( L, info.from_name );           lua_setfield ( L, -2, "from_name" );
        lua_pushstring ( L, info.text );                lua_setfield ( L, -2, "text" );
        lua_pushinteger ( L, info.type );               lua_setfield ( L, -2, "type" );
        lua_pushboolean ( L, info.suspicious != 0 );    lua_setfield ( L, -2, "suspicious" );
        lua_pushboolean ( L, info.type == -1 );         lua_setfield ( L, -2, "deleted" );
        lua_rawseti ( L, -2, ++count );
    }

    return 1;

}

static int L_DeleteLog ( lua_State *L ) { lua_pushboolean ( L, Host ()->computer_delete_log ( luaL_checkstring ( L, 1 ), (int) luaL_checkinteger ( L, 2 ) ) ); return 1; }

static int L_PlayerHandle      ( lua_State *L ) { PushStringOrNil ( L, Host ()->player_handle () ); return 1; }
static int L_PlayerConnectedIP ( lua_State *L ) { PushStringOrNil ( L, Host ()->player_connected_ip () ); return 1; }
static int L_PlayerRating      ( lua_State *L ) { lua_pushinteger ( L, Host ()->player_rating () ); return 1; }
static int L_PlayerBalance     ( lua_State *L ) { lua_pushinteger ( L, Host ()->player_balance () ); return 1; }

static int L_NewsPost   ( lua_State *L ) { Host ()->news_post ( luaL_checkstring ( L, 1 ), luaL_optstring ( L, 2, NULL ) ); return 0; }
static int L_EmailSend  ( lua_State *L ) { Host ()->email_player ( luaL_checkstring ( L, 1 ), luaL_checkstring ( L, 2 ), luaL_checkstring ( L, 3 ) ); return 0; }

static int L_Random        ( lua_State *L ) { lua_pushinteger ( L, Host ()->random ( (int) luaL_checkinteger ( L, 1 ), (int) luaL_checkinteger ( L, 2 ) ) ); return 1; }
static int L_RandomCompany ( lua_State *L ) { PushStringOrNil ( L, Host ()->random_company () ); return 1; }
static int L_Date          ( lua_State *L ) { PushStringOrNil ( L, Host ()->game_date () ); return 1; }


// ============================================================================
// Sandbox: require from the mod's own folder only

static int L_Require ( lua_State *L )
{

    const char *name = luaL_checkstring ( L, 1 );

    // Cached?
    lua_getfield ( L, LUA_REGISTRYINDEX, "uplink.loaded" );
    lua_getfield ( L, -1, name );
    if ( !lua_isnil ( L, -1 ) ) return 1;
    lua_pop ( L, 1 );

    // "tools.scrubber" -> <mod>/tools/scrubber.lua. No "..", no absolute paths.
    if ( strstr ( name, ".." ) || strpbrk ( name, "/\\:" ) || !*name )
        return luaL_error ( L, "require: bad module name '%s'", name );

    LuaMod *mod = GetLuaMod ( L );
    char path [1024];
    int len = snprintf ( path, sizeof ( path ), "%s", mod->path.c_str () );
    for ( const char *c = name; *c && len < (int) sizeof ( path ) - 5; ++c )
        path [len++] = ( *c == '.' ) ? '/' : *c;
    path [len] = '\0';
    strncat ( path, ".lua", sizeof ( path ) - strlen ( path ) - 1 );

    FILE *file = fopen ( path, "rb" );
    if ( !file ) return luaL_error ( L, "require: module '%s' not found in the mod folder", name );

    luaL_Buffer b;
    luaL_buffinit ( L, &b );
    char chunk [4096];
    size_t n;
    while ( ( n = fread ( chunk, 1, sizeof ( chunk ), file ) ) > 0 )
        luaL_addlstring ( &b, chunk, n );
    fclose ( file );
    luaL_pushresult ( &b );

    size_t size;
    const char *source = lua_tolstring ( L, -1, &size );
    char chunkname [256];
    snprintf ( chunkname, sizeof ( chunkname ), "@%s/%s.lua", mod->folder.c_str (), name );

    // Text only: precompiled bytecode can crash the VM
    if ( luaL_loadbufferx ( L, source, size, chunkname, "t" ) != LUA_OK )
        return lua_error ( L );

    lua_call ( L, 0, 1 );
    if ( lua_isnil ( L, -1 ) ) { lua_pop ( L, 1 ); lua_pushboolean ( L, 1 ); }

    lua_pushvalue ( L, -1 );
    lua_setfield ( L, -4, name );       // uplink.loaded[name]
    return 1;

}

static void SetFunctions ( lua_State *L, const luaL_Reg *funcs )
{

    luaL_setfuncs ( L, funcs, 0 );

}

static int SetupWorker ( lua_State *L )
{

    LuaMod *mod = GetLuaMod ( L );

    // Safe standard libraries only
    luaL_requiref ( L, LUA_GNAME, luaopen_base, 1 );          lua_pop ( L, 1 );
    luaL_requiref ( L, LUA_STRLIBNAME, luaopen_string, 1 );   lua_pop ( L, 1 );
    luaL_requiref ( L, LUA_TABLIBNAME, luaopen_table, 1 );    lua_pop ( L, 1 );
    luaL_requiref ( L, LUA_MATHLIBNAME, luaopen_math, 1 );    lua_pop ( L, 1 );
    luaL_requiref ( L, LUA_UTF8LIBNAME, luaopen_utf8, 1 );    lua_pop ( L, 1 );
    luaL_requiref ( L, LUA_COLIBNAME, luaopen_coroutine, 1 ); lua_pop ( L, 1 );

    // Remove the parts of base that reach files or load bytecode
    const char *removed [] = { "dofile", "loadfile", "load", "collectgarbage", NULL };
    for ( int i = 0; removed [i]; ++i ) {
        lua_pushnil ( L );
        lua_setglobal ( L, removed [i] );
    }

    lua_getglobal ( L, LUA_STRLIBNAME );
    lua_pushnil ( L );
    lua_setfield ( L, -2, "dump" );
    lua_pop ( L, 1 );

    lua_newtable ( L );
    lua_setfield ( L, LUA_REGISTRYINDEX, "uplink.loaded" );
    lua_newtable ( L );
    lua_setfield ( L, LUA_REGISTRYINDEX, TOOLS_KEY );

    lua_pushcfunction ( L, L_Require );
    lua_setglobal ( L, "require" );
    lua_pushcfunction ( L, L_Log );
    lua_setglobal ( L, "print" );

    // The uplink table
    static const luaL_Reg top [] = {
        { "log", L_Log }, { "random", L_Random }, { "random_company", L_RandomCompany }, { "date", L_Date },
        { NULL, NULL }
    };
    static const luaL_Reg missions [] = { { "register", L_MissionsRegister }, { NULL, NULL } };
    static const luaL_Reg software [] = { { "define", L_SoftwareDefine }, { NULL, NULL } };
    static const luaL_Reg world [] = {
        { "random_computer", L_RandomComputer }, { "computer", L_Computer },
        { "files", L_Files }, { "has_file", L_HasFile }, { "add_file", L_AddFile }, { "delete_file", L_DeleteFile },
        { "logs", L_Logs }, { "delete_log", L_DeleteLog },
        { NULL, NULL }
    };
    static const luaL_Reg player [] = {
        { "handle", L_PlayerHandle }, { "connected_ip", L_PlayerConnectedIP },
        { "rating", L_PlayerRating }, { "balance", L_PlayerBalance },
        { NULL, NULL }
    };
    static const luaL_Reg news [] = { { "post", L_NewsPost }, { NULL, NULL } };
    static const luaL_Reg email [] = { { "send", L_EmailSend }, { NULL, NULL } };

    lua_newtable ( L );
    SetFunctions ( L, top );
    lua_pushinteger ( L, UPLINK_PLUGIN_API_VERSION );   lua_setfield ( L, -2, "api_version" );
    lua_pushstring ( L, Host ()->game_version );        lua_setfield ( L, -2, "game_version" );
    lua_pushstring ( L, mod->folder.c_str () );         lua_setfield ( L, -2, "mod" );

    lua_newtable ( L ); SetFunctions ( L, missions ); lua_setfield ( L, -2, "missions" );
    lua_newtable ( L ); SetFunctions ( L, software ); lua_setfield ( L, -2, "software" );
    lua_newtable ( L ); SetFunctions ( L, world );    lua_setfield ( L, -2, "world" );
    lua_newtable ( L ); SetFunctions ( L, player );   lua_setfield ( L, -2, "player" );
    lua_newtable ( L ); SetFunctions ( L, news );     lua_setfield ( L, -2, "news" );
    lua_newtable ( L ); SetFunctions ( L, email );    lua_setfield ( L, -2, "email" );

    // Available as a global and through require("uplink")
    lua_pushvalue ( L, -1 );
    lua_setglobal ( L, "uplink" );
    lua_getfield ( L, LUA_REGISTRYINDEX, "uplink.loaded" );
    lua_pushvalue ( L, -2 );
    lua_setfield ( L, -2, "uplink" );
    lua_pop ( L, 2 );

    return 0;

}

static int RunMainWorker ( lua_State *L )
{

    lua_pushstring ( L, "main" );
    lua_insert ( L, 1 );
    lua_settop ( L, 1 );
    return L_Require ( L );

}


// ============================================================================
// Loading

bool ModLua_LoadMod ( const char *modfolder, const char *modpath, const char *mainluapath )
{

    LuaMod *mod = new LuaMod ();
    mod->folder       = modfolder;
    mod->path         = modpath;
    mod->active       = true;
    mod->instructions = 0;
    mod->memory       = 0;
    mod->L            = lua_newstate ( LimitedAlloc, mod );

    if ( !mod->L ) {
        printf ( "Mod %s: could not create a Lua state\n", modfolder );
        delete mod;
        return false;
    }

    s_mods.push_back ( mod );

    lua_sethook ( mod->L, InstructionHook, LUA_MASKCOUNT, MODLUA_HOOK_INTERVAL );

    if ( !RunProtected ( mod, SetupWorker, NULL, "setup" ) ) return false;
    if ( !RunProtected ( mod, RunMainWorker, NULL, "main.lua" ) ) return false;

    printf ( "Mod %s: main.lua loaded (%s)\n", modfolder, LUA_RELEASE );
    return true;

}

void ModLua_Shutdown ()
{

    // Tools still running would call back into a closed state
    for ( size_t i = 0; i < s_mods.size (); ++i )
        s_mods [i]->active = false;

    for ( size_t i = 0; i < s_mods.size (); ++i ) {
        if ( s_mods [i]->L ) lua_close ( s_mods [i]->L );
        s_mods [i]->L = NULL;
    }

    // LuaMod and LuaBinding objects are kept: software registry entries may
    // still point at them until the process exits, and they are tiny.

}
