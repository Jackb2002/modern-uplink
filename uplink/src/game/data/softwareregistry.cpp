// SoftwareRegistry.cpp
// See softwareregistry.h.

#include <string.h>
#include <stdio.h>

#include "app/app.h"
#include "app/globals.h"
#include "game/data/data.h"
#include "game/data/softwareregistry.h"

#include "world/computer/databank.h"

#include "mmgr.h"


// Pointers handed out by Define/Find/Get stay valid until Shutdown, so
// entries are allocated individually rather than stored by value.
static std::vector<SoftwareDef *> s_software;


static SoftwareDef *FindMutable ( const char *name )
{

    if ( !name ) return NULL;

    for ( size_t i = 0; i < s_software.size (); ++i )
        if ( s_software [i]->name == name )
            return s_software [i];

    return NULL;

}

void SoftwareRegistry::Initialise ()
{

    Shutdown ();

    // Shop entries. SOFTWARE_UPGRADES lists each version of a program as its
    // own row, so rows with the same name become versions of one entry.

    for ( int i = 0; i < NUM_STARTINGSOFTWAREUPGRADES; ++i ) {

        const ComputerUpgrade &cu = SOFTWARE_UPGRADES [i];

        SoftwareDef *def = Define ( cu.name );
        def->TYPE = cu.TYPE;
        AddVersion ( cu.name, cu.data, cu.cost, cu.size, cu.description );

    }

    // How to run each one

    RegisterBuiltinSoftwareTasks ();

}

void SoftwareRegistry::Shutdown ()
{

    for ( size_t i = 0; i < s_software.size (); ++i )
        delete s_software [i];

    s_software.clear ();

}

SoftwareDef *SoftwareRegistry::Define ( const char *name )
{

    UplinkAssert ( name );

    SoftwareDef *def = FindMutable ( name );
    if ( def ) return def;

    def = new SoftwareDef ();
    def->name = name;
    def->TYPE = SOFTWARETYPE_OTHER;
    s_software.push_back ( def );
    return def;

}

void SoftwareRegistry::ClearVersions ( const char *name )
{

    SoftwareDef *def = FindMutable ( name );
    if ( def ) def->versions.clear ();

}

void SoftwareRegistry::AddVersion ( const char *name, int version, int cost, int size, const char *description )
{

    SoftwareDef *def = Define ( name );

    SoftwareVersionInfo info;
    info.version     = version;
    info.cost        = cost;
    info.size        = size;
    info.description = description ? description : "";

    // Keep versions sorted, lowest first, as the shop expects
    std::vector<SoftwareVersionInfo>::iterator it = def->versions.begin ();
    while ( it != def->versions.end () && it->version <= version ) ++it;
    def->versions.insert ( it, info );

}

void SoftwareRegistry::SetTaskFactory ( const char *name, SoftwareTaskFactory factory, void *userdata, bool followMouse )
{

    SoftwareDef *def = Define ( name );
    def->createTask  = factory;
    def->userdata    = userdata;
    def->followMouse = followMouse;

}

const SoftwareDef *SoftwareRegistry::Find ( const char *name )
{

    return FindMutable ( name );

}

int SoftwareRegistry::Count ()
{

    return (int) s_software.size ();

}

const SoftwareDef *SoftwareRegistry::Get ( int index )
{

    if ( index < 0 || index >= (int) s_software.size () ) return NULL;
    return s_software [index];

}

UplinkTask *SoftwareRegistry::CreateTask ( const char *name, float version, bool *followMouse )
{

    const SoftwareDef *def = Find ( name );
    if ( !def || !def->createTask ) return NULL;

    if ( followMouse ) *followMouse = def->followMouse;
    return def->createTask ( name, version, def->userdata );

}
