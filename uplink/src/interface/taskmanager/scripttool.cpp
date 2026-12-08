// ScriptTool.cpp
// See scripttool.h.

#ifdef WIN32
#include <windows.h>
#endif

#include <string.h>

#include "eclipse.h"
#include "vanbakel.h"
#include "gucci.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/opengl_interface.h"
#include "app/serialise.h"

#include "game/game.h"

#include "interface/interface.h"
#include "interface/taskmanager/taskmanager.h"
#include "interface/taskmanager/scripttool.h"

#include "app/modhost.h"

#include "world/world.h"
#include "world/player.h"
#include "world/vlocation.h"

#include "mmgr.h"


#define SCRIPTTOOL_BARWIDTH 120

// Callbacks are skipped once the mod has been turned off (after an error,
// or at shutdown); the tool then just closes.
#define CALLBACK_OK(cb) ( binding->callbacks.cb && IsCodeModActive ( binding->modfolder.c_str () ) )


ScriptTool::ScriptTool ( const char *newname, const ScriptToolBinding *newbinding ) : UplinkTask ()
{

    UplinkAssert ( newbinding );

    binding     = newbinding;
    name        = newname ? newname : "";
    handle.self = this;
    user        = NULL;
    progress    = 0.0f;
    caption     = "Select a target";
    finishing   = false;
    stopped     = false;

}

ScriptTool::~ScriptTool ()
{

    // Closed by the player, by Finish, or by the task manager resetting
    if ( !stopped ) {
        stopped = true;
        if ( CALLBACK_OK ( on_stop ) )
            binding->callbacks.on_stop ( binding->userdata, &handle );
    }

}

ScriptTool *ScriptTool::FromHandle ( UplinkTool *tool )
{

    return tool ? tool->self : NULL;

}

void ScriptTool::ButtonNames ( char *title, char *border, char *progressbar, char *close, size_t size )
{

    int pid = SvbLookupPID ( this );

    snprintf ( title,       size, "scripttool_title %d", pid );
    snprintf ( border,      size, "scripttool_border %d", pid );
    snprintf ( progressbar, size, "scripttool_progress %d", pid );
    snprintf ( close,       size, "scripttool_close %d", pid );

}

void ScriptTool::SetProgress ( float newprogress )
{

    if ( newprogress < 0.0f ) newprogress = 0.0f;
    if ( newprogress > 1.0f ) newprogress = 1.0f;
    progress = newprogress;
    UpdateProgressButton ();

}

void ScriptTool::SetCaption ( const char *newcaption )
{

    caption = newcaption ? newcaption : "";
    UpdateProgressButton ();

}

void ScriptTool::Finish ()
{

    finishing = true;

}

void ScriptTool::UpdateProgressButton ()
{

    if ( !IsInterfaceVisible () ) return;

    char stitle [128], sborder [128], sprogress [128], sclose [128];
    ButtonNames ( stitle, sborder, sprogress, sclose, sizeof ( stitle ) );

    Button *button = EclGetButton ( sprogress );
    if ( !button ) return;

    button->width = (int) ( SCRIPTTOOL_BARWIDTH * progress );
    if ( button->width < 1 ) button->width = 1;
    button->SetCaption ( (char *) caption.c_str () );
    EclDirtyButton ( sprogress );

}

void ScriptTool::RemoveIfFinished ()
{

    // Call last: removing the task deletes this object
    if ( finishing ) SvbRemoveTask ( this );

}

void ScriptTool::SetTarget ( UplinkObject *uo, char *uos, int uoi )
{

    if ( !uo ) return;

    UplinkToolTarget target;
    target.index  = -1;
    target.button = uos;
    target.ip     = NULL;

    switch ( uo->GetOBJECTID () ) {
        case OID_LOGBANK:       target.kind = "logbank";    target.index = uoi;   break;
        case OID_DATABANK:      target.kind = "databank";   target.index = uoi;   break;
        case OID_RECORDBANK:    target.kind = "recordbank"; target.index = uoi;   break;
        case OID_COMPUTER:      target.kind = "computer";                         break;
        case OID_LANCOMPUTER:   target.kind = "lan";        target.index = uoi;   break;
        default:                target.kind = "other";      target.index = uoi;   break;
    }

    Player *player = game->GetWorld ()->GetPlayer ();
    if ( player && player->IsConnected () && player->GetRemoteHost () )
        target.ip = player->GetRemoteHost ()->ip;

    // Move onto the thing that was clicked, like the built-in tools
    Button *button = uos ? EclGetButton ( uos ) : NULL;
    if ( button ) MoveTo ( button->x, button->y, 1000 );

    if ( CALLBACK_OK ( on_target ) )
        binding->callbacks.on_target ( binding->userdata, &handle, &target );

    RemoveIfFinished ();

}

void ScriptTool::MoveTo ( int x, int y, int time_ms )
{

    UplinkTask::MoveTo ( x, y, time_ms );

    char stitle [128], sborder [128], sprogress [128], sclose [128];
    ButtonNames ( stitle, sborder, sprogress, sclose, sizeof ( stitle ) );

    EclRegisterMovement ( stitle, x, y, time_ms );
    EclRegisterMovement ( sborder, x + 20, y, time_ms );
    EclRegisterMovement ( sprogress, x + 20, y + 1, time_ms );
    EclRegisterMovement ( sclose, x + 20 + SCRIPTTOOL_BARWIDTH, y + 1, time_ms );

    EclButtonBringToFront ( stitle );
    EclButtonBringToFront ( sborder );
    EclButtonBringToFront ( sprogress );
    EclButtonBringToFront ( sclose );

}

void ScriptTool::BorderDraw ( Button *button, bool highlighted, bool clicked )
{

    Gfx2d_FillGradientRect ( button->x, button->y, button->width, button->height,
        clicked ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.2f, 0.2f, 0.5f, ALPHA} : Gfx2dColor{0.2f, 0.2f, 0.4f, ALPHA},
        clicked ? Gfx2dColor{0.7f, 0.7f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : Gfx2dColor{0.3f, 0.3f, 0.5f, ALPHA},
        clicked ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.2f, 0.2f, 0.5f, ALPHA} : Gfx2dColor{0.2f, 0.2f, 0.4f, ALPHA},
        clicked ? Gfx2dColor{0.7f, 0.7f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : Gfx2dColor{0.3f, 0.3f, 0.5f, ALPHA} );

    if ( highlighted || clicked ) {
        Gfx2d_SetColor ( 0.3f, 0.3f, 0.7f, 1.0f );
        border_draw ( button );
    }

}

void ScriptTool::ProgressDraw ( Button *button, bool highlighted, bool clicked )
{

    UplinkAssert ( button );

    Gfx2d_SetColor ( 0.0f, 1.5f - ( button->width / (float) SCRIPTTOOL_BARWIDTH ), 0.5f, 0.6f );
    Gfx2d_FillRect ( button->x, button->y, button->width, button->height );

    Gfx2d_SetColor ( 1.0f, 1.0f, 1.0f, 1.0f );
    GciDrawText ( button->x + 5, ( button->y + button->height / 2 ) + 3, button->caption, HELVETICA_10 );

}

void ScriptTool::CloseClick ( Button *button )
{

    int pid;
    char bname [64];
    sscanf ( button->name, "%s %d", bname, &pid );

    SvbRemoveTask ( pid );

}

void ScriptTool::BorderClick ( Button *button )
{

    int pid;
    char bname [64];
    sscanf ( button->name, "%s %d", bname, &pid );

    game->GetInterface ()->GetTaskManager ()->SetTargetProgram ( pid );

}

void ScriptTool::Initialise ()
{

    if ( CALLBACK_OK ( on_start ) )
        binding->callbacks.on_start ( binding->userdata, &handle );

    // A tool that finishes straight away (e.g. one that only shows a
    // message) is removed on its first tick, once the task list is settled.

}

void ScriptTool::Tick ( int n )
{

    if ( finishing ) {
        SvbRemoveTask ( this );
        return;
    }

    if ( !IsCodeModActive ( binding->modfolder.c_str () ) ) {
        SvbRemoveTask ( this );
        return;
    }

    if ( CALLBACK_OK ( on_tick ) )
        binding->callbacks.on_tick ( binding->userdata, &handle, n );

    RemoveIfFinished ();

}

void ScriptTool::CreateInterface ()
{

    if ( IsInterfaceVisible () ) return;

    char stitle [128], sborder [128], sprogress [128], sclose [128];
    ButtonNames ( stitle, sborder, sprogress, sclose, sizeof ( stitle ) );

    char tooltip [128];
    snprintf ( tooltip, sizeof ( tooltip ), "%s v%1.1f", name.c_str (), version );
    for ( char *c = tooltip; *c; ++c ) if ( *c == '_' ) *c = ' ';

    char closetip [128];
    snprintf ( closetip, sizeof ( closetip ), "Close %s", name.c_str () );
    for ( char *c = closetip; *c; ++c ) if ( *c == '_' ) *c = ' ';

    int x = 265, y = 450;

    EclRegisterButton ( x, y, 20, 15, "", tooltip, stitle );
    button_assignbitmap ( stitle, (char *) ( binding->icon.empty () ? "software/go.tif" : binding->icon.c_str () ) );

    EclRegisterButton ( x + 20, y, SCRIPTTOOL_BARWIDTH, 15, "", "", sborder );
    EclRegisterButtonCallbacks ( sborder, BorderDraw, BorderClick, button_click, button_highlight );

    EclRegisterButton ( x + 20, y + 1, 1, 13, (char *) caption.c_str (), tooltip, sprogress );
    EclRegisterButtonCallbacks ( sprogress, ProgressDraw, BorderClick, button_click, button_highlight );

    EclRegisterButton ( x + 20 + SCRIPTTOOL_BARWIDTH, y + 1, 13, 13, "", closetip, sclose );
    button_assignbitmaps ( sclose, "close.tif", "close_h.tif", "close_c.tif" );
    EclRegisterButtonCallback ( sclose, CloseClick );

    UpdateProgressButton ();

}

void ScriptTool::RemoveInterface ()
{

    if ( !IsInterfaceVisible () ) return;

    char stitle [128], sborder [128], sprogress [128], sclose [128];
    ButtonNames ( stitle, sborder, sprogress, sclose, sizeof ( stitle ) );

    EclRemoveButton ( stitle );
    EclRemoveButton ( sborder );
    EclRemoveButton ( sprogress );
    EclRemoveButton ( sclose );

}

void ScriptTool::ShowInterface ()
{

    if ( !IsInterfaceVisible () ) CreateInterface ();

    char stitle [128], sborder [128], sprogress [128], sclose [128];
    ButtonNames ( stitle, sborder, sprogress, sclose, sizeof ( stitle ) );

    EclButtonBringToFront ( stitle );
    EclButtonBringToFront ( sborder );
    EclButtonBringToFront ( sprogress );
    EclButtonBringToFront ( sclose );

}

bool ScriptTool::IsInterfaceVisible ()
{

    char sborder [128];
    snprintf ( sborder, sizeof ( sborder ), "scripttool_border %d", SvbLookupPID ( this ) );
    return ( EclGetButton ( sborder ) != NULL );

}
