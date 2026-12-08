/*
    uplink_plugin.h
    The code mod API for modern-uplink.

    This one header is the whole contract between the game and code mods.
    Lua mods use it through the "uplink" table (the game wraps these same
    functions), and native plugins (.dll on Windows, .dylib on macOS) call
    it directly. It is plain C so a plugin can be built with any compiler.

    A native plugin exports three functions:

        UPLINK_PLUGIN_EXPORT int  uplink_plugin_api_version ( void );
        UPLINK_PLUGIN_EXPORT int  uplink_plugin_init ( const UplinkHost *host, const char *modfolder );
        UPLINK_PLUGIN_EXPORT void uplink_plugin_shutdown ( void );

    uplink_plugin_api_version returns UPLINK_PLUGIN_API_VERSION as it was
    when the plugin was built. The game refuses plugins built for a newer
    API than its own. uplink_plugin_init is called once at startup, after the
    built-in content is registered; register missions and software from it
    and return 1, or return 0 to be disabled. Keep the host pointer: it stays
    valid until uplink_plugin_shutdown.

    Rules for callbacks:
    - Strings passed to you are only valid during the call. Copy them.
    - Strings you pass to the game are copied before the call returns.
    - World functions (computers, files, logs, the player) return 0, NULL or
      empty results when no game is running, so they are only useful inside
      callbacks.
    - Everything runs on the game's main thread.

    Versioning: new functions are only ever added to the end of UplinkHost,
    and api_version goes up when they are. Check host->api_version before
    using a function added after the version you need.
*/

#ifndef UPLINK_PLUGIN_H
#define UPLINK_PLUGIN_H

#ifdef __cplusplus
extern "C" {
#endif

#define UPLINK_PLUGIN_API_VERSION 1

#if defined(_WIN32)
#  define UPLINK_PLUGIN_EXPORT __declspec(dllexport)
#else
#  define UPLINK_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

/* Software types, the same values as SOFTWARETYPE_* in the game. They pick
   the software menu category a tool appears in. */
#define UPLINK_SOFTWARE_FILEUTIL    1
#define UPLINK_SOFTWARE_HWDRIVER    2
#define UPLINK_SOFTWARE_SECURITY    3
#define UPLINK_SOFTWARE_CRACKERS    4
#define UPLINK_SOFTWARE_BYPASSER    5
#define UPLINK_SOFTWARE_LANTOOL     6
#define UPLINK_SOFTWARE_OTHER       10

#define UPLINK_MAX_MISSION_LINKS    8
#define UPLINK_MAX_MISSION_DATA     250     /* Bytes of mission data saved with each mission */
#define UPLINK_NUM_RATINGS          17      /* Uplink ratings 0 (Unregistered) to 16 (TERMINAL) */


/* === Missions ============================================================ */

/* Filled in by a mission type's generate callback. Unset strings may be NULL.
   Unset numbers may be 0, in which case the game picks: difficulty defaults
   to the type's min_rating, min_rating to difficulty, accept_rating to
   min_rating + 1. */
typedef struct UplinkMissionSpec
{
    const char *description;        /* One line shown on the BBS. Required. */
    const char *details;            /* Shown on the BBS before accepting. NULL = generated from payment and difficulty. */
    const char *fulldetails;        /* Shown after accepting: the actual target. Required. */
    const char *why_so_much_money;  /* Answers to the BBS questions, may be NULL */
    const char *how_secure;
    const char *who_is_the_target;

    int payment;                    /* Credits */
    int difficulty;
    int min_rating;                 /* Uplink rating needed to see the mission */
    int accept_rating;              /* Uplink rating needed to accept it without asking */

    const char *links [UPLINK_MAX_MISSION_LINKS];  /* IPs added to the player's links on accepting */
    int num_links;

    /* Up to UPLINK_MAX_MISSION_DATA bytes saved with the mission and handed
       back to check_complete. Use it for the target IP, file names and so
       on, e.g. "ip=123.45.6.7;file=ledger.dat". */
    const char *data;
} UplinkMissionSpec;

/* A mission of your type, as passed to check_complete */
typedef struct UplinkMissionInfo
{
    const char *type_id;            /* "modfolder:name" */
    const char *employer;
    const char *contact;            /* Email address the player replies to */
    const char *data;               /* What generate put in UplinkMissionSpec.data */
    int payment;
    int difficulty;
} UplinkMissionInfo;

/* The email the player sent to the mission contact */
typedef struct UplinkReplyInfo
{
    const char *from;
    const char *subject;
    const char *body;
    const char *attachment_title;   /* NULL if nothing attached */
    int attachment_encrypted;       /* Encryption level of the attachment, 0 = none */
    int attachment_compressed;
} UplinkReplyInfo;

/* Return 1 if a mission was filled in, 0 to skip (e.g. no suitable target).
   employer is the company offering the job. Strings you put in out must
   stay valid until your function is called again (static buffers are fine). */
typedef int (*UplinkMissionGenerateFn) ( void *userdata, const char *employer, UplinkMissionSpec *out );

/* Called when the player replies to the mission contact. Return 1 if the
   mission is complete (the game pays the player and closes it). Return 0 if
   not, and optionally write the reason into reason (it is sent back to the
   player in an email). */
typedef int (*UplinkMissionCheckFn) ( void *userdata, const UplinkMissionInfo *mission,
                                      const UplinkReplyInfo *reply, char *reason, int reasonsize );

typedef struct UplinkMissionType
{
    const char *name;               /* Unique within your mod, e.g. "plant_evidence". Saved with each mission. */

    /* How often the type appears, per Uplink rating: roughly the percentage
       of new missions at that rating that are this type. 0 = never. */
    int weights [UPLINK_NUM_RATINGS];

    UplinkMissionGenerateFn generate;
    UplinkMissionCheckFn    check_complete;
} UplinkMissionType;


/* === Software tools ====================================================== */

typedef struct UplinkTool UplinkTool;   /* A running copy of a tool. Valid until on_stop returns. */

/* What the player clicked on with the tool */
typedef struct UplinkToolTarget
{
    const char *kind;       /* "logbank", "databank", "computer", "recordbank", "lan" or "other" */
    const char *ip;         /* IP of the computer the target belongs to (usually the one you're connected to), may be NULL */
    int index;              /* Log or file index for "logbank" and "databank", otherwise -1 */
    const char *button;     /* Name of the interface button that was clicked */
} UplinkToolTarget;

typedef struct UplinkToolCallbacks
{
    void (*on_start)  ( void *userdata, UplinkTool *tool );                                 /* May be NULL */
    void (*on_target) ( void *userdata, UplinkTool *tool, const UplinkToolTarget *target ); /* May be NULL */
    void (*on_tick)   ( void *userdata, UplinkTool *tool, int ticks );                      /* May be NULL. About 10 ticks per second. */
    void (*on_stop)   ( void *userdata, UplinkTool *tool );                                 /* May be NULL. The tool is closing. */
} UplinkToolCallbacks;


/* === Plain data returned by world queries ================================ */

typedef struct UplinkLogInfo
{
    const char *date;       /* e.g. "12:34.56, 24 March 2010" */
    const char *from_ip;
    const char *from_name;
    const char *text;
    int type;               /* LOG_TYPE_* from the game: 0 = none, 1 = text, 2 = connection opened, ... 9 = deleted */
    int suspicious;         /* 0 = not suspicious */
} UplinkLogInfo;

typedef struct UplinkFileInfo
{
    const char *title;
    int size;
    int encrypted;
    int compressed;
} UplinkFileInfo;


/* === The host: everything the game offers ================================ */

typedef struct UplinkHost
{
    int api_version;        /* The game's UPLINK_PLUGIN_API_VERSION */
    const char *game_version;

    /* Writes a line to debug.log, prefixed with the mod's name */
    void (*log) ( const char *modfolder, const char *message );

    /* --- Registration (call from init) ------------------------------------ */

    /* Adds a mission type. Returns 0 if the type is invalid. */
    int  (*register_mission) ( const char *modfolder, const UplinkMissionType *type, void *userdata );

    /* Adds software, or changes it if the name already exists (built-in
       software included). type is UPLINK_SOFTWARE_*. */
    void (*software_define) ( const char *modfolder, const char *name, int type );
    /* Replaces the shop versions of a program with none, so add_version
       calls start from an empty list. */
    void (*software_clear_versions) ( const char *name );
    void (*software_add_version) ( const char *name, int version, int cost, int size, const char *description );
    /* Makes the software runnable as a tool with these callbacks.
       follow_mouse: the tool window follows the mouse until it gets a target. */
    void (*software_set_tool) ( const char *name, const UplinkToolCallbacks *callbacks, void *userdata, int follow_mouse );
    /* Icon shown on the tool's window, e.g. "software/log.tif" or an image
       your mod ships. Call after software_set_tool. */
    void (*software_set_icon) ( const char *name, const char *image );

    /* --- Running tools ---------------------------------------------------- */

    float (*tool_version) ( UplinkTool *tool );
    const char *(*tool_name) ( UplinkTool *tool );
    void  (*tool_set_progress) ( UplinkTool *tool, float progress );       /* 0 to 1 */
    void  (*tool_set_caption) ( UplinkTool *tool, const char *caption );
    void  (*tool_finish) ( UplinkTool *tool );                              /* Closes the tool after this callback */
    void  (*tool_set_user) ( UplinkTool *tool, void *user );                /* Your own per-tool pointer */
    void *(*tool_get_user) ( UplinkTool *tool );

    /* --- World: computers -------------------------------------------------- */

    /* IP of a random computer that random events may target. type: "any",
       "internal", "public", "bank", "lan", "mainframe". NULL if none found. */
    const char *(*computer_random) ( const char *type );
    const char *(*computer_name) ( const char *ip );        /* NULL if no such computer */
    const char *(*computer_company) ( const char *ip );
    int  (*computer_exists) ( const char *ip );

    int  (*computer_num_files) ( const char *ip );
    int  (*computer_file) ( const char *ip, int index, UplinkFileInfo *out );       /* 1 if there is a file at index */
    int  (*computer_has_file) ( const char *ip, const char *title );
    int  (*computer_add_file) ( const char *ip, const char *title, int size, int encrypted );
    int  (*computer_delete_file) ( const char *ip, const char *title );             /* Number of files deleted */

    int  (*computer_num_logs) ( const char *ip );
    int  (*computer_log) ( const char *ip, int index, UplinkLogInfo *out );         /* 1 if there is a log at index */
    /* Replaces a log with a "deleted" marker, like Log_Deleter V1. Returns 1 on success. */
    int  (*computer_delete_log) ( const char *ip, int index );

    /* --- World: the player --------------------------------------------------- */

    const char *(*player_handle) ( void );
    const char *(*player_connected_ip) ( void );    /* Computer the player is connected to, NULL if none */
    int  (*player_rating) ( void );                 /* Uplink rating, 0 to 16 */
    int  (*player_balance) ( void );                /* Credits in the player's accounts */

    /* --- World: news and email ----------------------------------------------- */

    void (*news_post) ( const char *headline, const char *details );
    void (*email_player) ( const char *from, const char *subject, const char *body );

    /* --- Utilities ----------------------------------------------------------- */

    int  (*random) ( int min, int max );            /* Inclusive */
    const char *(*random_company) ( void );
    const char *(*game_date) ( void );

} UplinkHost;


/* Exported by native plugins */
typedef int  (*UplinkPluginApiVersionFn) ( void );
typedef int  (*UplinkPluginInitFn) ( const UplinkHost *host, const char *modfolder );
typedef void (*UplinkPluginShutdownFn) ( void );

#ifdef __cplusplus
}
#endif

#endif /* UPLINK_PLUGIN_H */
