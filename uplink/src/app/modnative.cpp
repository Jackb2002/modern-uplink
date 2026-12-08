// ModNative.cpp
// Native code mod plugins. See modnative.h and modapi/uplink_plugin.h.

#ifdef WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "app/app.h"
#include "app/globals.h"
#include "app/modhost.h"
#include "app/modnative.h"

#include "modapi/uplink_plugin.h"

#include "mmgr.h"


#if defined(WIN32)
#  define PLUGIN_EXTENSION ".dll"
#elif defined(__APPLE__)
#  define PLUGIN_EXTENSION ".dylib"
#else
#  define PLUGIN_EXTENSION ".so"
#endif


struct NativePlugin
{
    std::string             folder;
    void                   *library;
    UplinkPluginShutdownFn  shutdown;
};

static std::vector<NativePlugin> s_plugins;


static void *OpenLibrary ( const char *path, char *error, size_t errorsize )
{

#ifdef WIN32
    HMODULE module = LoadLibraryA ( path );
    if ( !module ) snprintf ( error, errorsize, "LoadLibrary failed with error %lu", (unsigned long) GetLastError () );
    return (void *) module;
#else
    void *library = dlopen ( path, RTLD_NOW | RTLD_LOCAL );
    if ( !library ) snprintf ( error, errorsize, "%s", dlerror () );
    return library;
#endif

}

static void *GetSymbol ( void *library, const char *name )
{

#ifdef WIN32
    return (void *) GetProcAddress ( (HMODULE) library, name );
#else
    return dlsym ( library, name );
#endif

}

static void CloseLibrary ( void *library )
{

#ifdef WIN32
    FreeLibrary ( (HMODULE) library );
#else
    dlclose ( library );
#endif

}

bool ModNative_LoadPlugin ( const char *modfolder, const char *modpath, const char *pluginname )
{

    // Plugin names are plain file names inside the mod folder
    if ( strstr ( pluginname, ".." ) || strpbrk ( pluginname, "/\\:" ) ) {
        DisableCodeMod ( modfolder, "plugin name must be a file name inside the mod folder" );
        return false;
    }

    char path [SIZE_APP_PATH + 128];
    snprintf ( path, sizeof ( path ), "%s%s%s", modpath, pluginname, PLUGIN_EXTENSION );

    char error [512] = "";
    void *library = OpenLibrary ( path, error, sizeof ( error ) );
    if ( !library ) {
        char reason [768];
        snprintf ( reason, sizeof ( reason ), "could not load %s (%s)", path, error );
        DisableCodeMod ( modfolder, reason );
        return false;
    }

    UplinkPluginApiVersionFn apiVersion = (UplinkPluginApiVersionFn) GetSymbol ( library, "uplink_plugin_api_version" );
    UplinkPluginInitFn       init       = (UplinkPluginInitFn)       GetSymbol ( library, "uplink_plugin_init" );
    UplinkPluginShutdownFn   shutdown   = (UplinkPluginShutdownFn)   GetSymbol ( library, "uplink_plugin_shutdown" );

    if ( !apiVersion || !init ) {
        CloseLibrary ( library );
        DisableCodeMod ( modfolder, "plugin doesn't export uplink_plugin_api_version and uplink_plugin_init" );
        return false;
    }

    int version = apiVersion ();
    if ( version < 1 || version > UPLINK_PLUGIN_API_VERSION ) {
        CloseLibrary ( library );
        char reason [256];
        snprintf ( reason, sizeof ( reason ), "plugin was built for code mod API %d, this game has %d",
                         version, UPLINK_PLUGIN_API_VERSION );
        DisableCodeMod ( modfolder, reason );
        return false;
    }

    if ( !init ( GetModHost (), modfolder ) ) {
        // Leave it loaded: it may have registered callbacks before failing,
        // and the mod being off stops them being used.
        DisableCodeMod ( modfolder, "plugin init returned 0" );
        NativePlugin plugin = { modfolder, library, NULL };
        s_plugins.push_back ( plugin );
        return false;
    }

    NativePlugin plugin = { modfolder, library, shutdown };
    s_plugins.push_back ( plugin );

    printf ( "Mod %s: native plugin %s loaded (API %d)\n", modfolder, path, version );
    return true;

}

void ModNative_Shutdown ()
{

    // Plugins are not unloaded: the software registry and running tools may
    // still hold their callbacks until the process exits.
    for ( size_t i = 0; i < s_plugins.size (); ++i )
        if ( s_plugins [i].shutdown ) s_plugins [i].shutdown ();

    s_plugins.clear ();

}
