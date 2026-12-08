#ifndef _included_softwareregistry_h
#define _included_softwareregistry_h

// SoftwareRegistry.h
// Every piece of software the game knows about: what the shop sells (name,
// type, and cost, size and description per version) and how to run it (a
// factory that creates the UplinkTask).
//
// Built-in software is registered from SOFTWARE_UPGRADES and the built-in
// task classes. Mods (Lua scripts and native plugins) register into the same
// registry afterwards, so they can add new software or replace a built-in
// entry by name.
//
// The shop list, Gateway::GiveAllSoftware and TaskManager::RunSoftware all
// read from here, so a new entry shows up everywhere at once.

#include <string>
#include <vector>

class UplinkTask;

// Creates the task for a piece of software. userdata is whatever was passed
// to SetTaskFactory. Return NULL if the task can't be created.
typedef UplinkTask *(*SoftwareTaskFactory) ( const char *name, float version, void *userdata );

struct SoftwareVersionInfo
{
    int         version;        // Version number shown in the shop, e.g. 1 for V1.0
    int         cost;           // Credits
    int         size;           // Gigaquads of memory
    std::string description;
};

struct SoftwareDef
{
    std::string name;           // e.g. "Password_Breaker". Used in the shop, memory banks and saves
    int         TYPE;           // SOFTWARETYPE_* from world/computer/databank.h

    // Versions sold in the shop, lowest first. Empty = never sold (e.g. Tutorial).
    std::vector<SoftwareVersionInfo> versions;

    // How to run it. NULL = can't be run from the software menu (HUD upgrades,
    // drivers).
    SoftwareTaskFactory createTask;
    void               *userdata;
    bool                followMouse;    // Task window follows the mouse until it gets a target

    std::string source;         // "builtin", or the mod folder that last changed this entry

    SoftwareDef () : TYPE (0), createTask (NULL), userdata (NULL), followMouse (false), source ("builtin") {}
};


class SoftwareRegistry
{

public:

    // Clears the registry and registers all built-in software. Call once at
    // startup, before any mods register.
    static void Initialise ();
    static void Shutdown ();

    // Returns the entry with this name, creating an empty one at the end of
    // the list if there isn't one. Use this to add or change software.
    static SoftwareDef *Define ( const char *name );

    // Removes all shop versions of an entry, so the next AddVersion calls
    // replace them instead of adding to them.
    static void ClearVersions ( const char *name );
    static void AddVersion ( const char *name, int version, int cost, int size, const char *description );

    static void SetTaskFactory ( const char *name, SoftwareTaskFactory factory, void *userdata, bool followMouse );

    // Lookups. Find returns NULL if there's no such software.
    static const SoftwareDef *Find ( const char *name );
    static int Count ();
    static const SoftwareDef *Get ( int index );

    // Creates the task for this software, or NULL if it isn't runnable.
    // followMouse is set from the entry if not NULL.
    static UplinkTask *CreateTask ( const char *name, float version, bool *followMouse );

};

// Registers the built-in task classes. Defined in interface/taskmanager/taskmanager.cpp,
// which already includes all of them.
void RegisterBuiltinSoftwareTasks ();

#endif // _included_softwareregistry_h
