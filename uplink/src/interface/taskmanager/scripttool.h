#ifndef _included_scripttool_h
#define _included_scripttool_h

// ScriptTool.h
// A software tool whose behaviour comes from a code mod (Lua or a native
// plugin) through the UplinkToolCallbacks in modapi/uplink_plugin.h.
//
// The window is the same shape as the built-in tools: an icon, a progress
// bar with a caption, and a close button. Clicking the bar picks the tool
// as the target program again, so the player can point it at something else.

#include <string>

#include "interface/taskmanager/uplinktask.h"
#include "modapi/uplink_plugin.h"

class ScriptTool;
class Button;

// The handle mods get. Kept inside ScriptTool so it lives exactly as long
// as the tool.
struct UplinkTool
{
    ScriptTool *self;
};

// What a mod registered for one piece of software. Owned by the mod host
// and kept until shutdown.
struct ScriptToolBinding
{
    std::string         modfolder;
    std::string         icon;           // Image path, e.g. "software/log.tif"
    UplinkToolCallbacks callbacks;
    void               *userdata;
};


class ScriptTool : public UplinkTask
{

protected:

    const ScriptToolBinding *binding;
    std::string name;

    UplinkTool handle;
    void      *user;

    float       progress;
    std::string caption;
    bool        finishing;          // tool_finish was called, remove after the callback
    bool        stopped;            // on_stop already called

protected:

    void ButtonNames ( char *title, char *border, char *progressbar, char *close, size_t size );
    void UpdateProgressButton ();
    void RemoveIfFinished ();

    static void BorderDraw   ( Button *button, bool highlighted, bool clicked );
    static void ProgressDraw ( Button *button, bool highlighted, bool clicked );
    static void CloseClick   ( Button *button );
    static void BorderClick  ( Button *button );

public:

    ScriptTool ( const char *name, const ScriptToolBinding *binding );
    ~ScriptTool ();

    // Used by the mod host to implement UplinkHost's tool functions
    static ScriptTool *FromHandle ( UplinkTool *tool );
    UplinkTool *GetHandle () { return &handle; }

    const char *GetName () { return name.c_str (); }
    void  SetProgress ( float newprogress );
    void  SetCaption ( const char *newcaption );
    void  Finish ();
    void  SetUser ( void *newuser ) { user = newuser; }
    void *GetUser () { return user; }

    // UplinkTask
    void SetTarget ( UplinkObject *uo, char *uos, int uoi );
    void MoveTo ( int x, int y, int time_ms );

    void Initialise ();
    void Tick ( int n );

    void CreateInterface ();
    void RemoveInterface ();
    void ShowInterface ();

    bool IsInterfaceVisible ();

};

#endif // _included_scripttool_h
