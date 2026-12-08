
#ifdef WIN32
#include <windows.h>
#endif




#include "eclipse.h"
#include "vanbakel.h"
#include "gucci.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/opengl_interface.h"
#include "app/serialise.h"

#include "game/game.h"
#include "game/data/data.h"
#include "game/data/worldconfig.h"

#include "interface/interface.h"
#include "interface/taskmanager/taskmanager.h"
#include "interface/taskmanager/decypher.h"
#include "interface/remoteinterface/remoteinterface.h"
#include "interface/remoteinterface/cypherscreen_interface.h"

#include "world/world.h"
#include "world/player.h"
#include "world/computer/computer.h"
#include "world/computer/databank.h"
#include "world/computer/computerscreen/cypherscreen.h"
#include "world/generator/numbergenerator.h"

#include "mmgr.h"


Decypher::Decypher () : UplinkTask ()
{
	
	status = DECYPHER_OFF;
	numticksrequired = 0;
	progress = 0;

}

Decypher::~Decypher ()
{
}

void Decypher::MoveTo ( int x, int y, int time_ms )
{

	UplinkTask::MoveTo ( x, y, time_ms );

	int pid = SvbLookupPID ( this );

	char stitle    [128];
	char sborder   [128];
	char sprogress [128];
	char sclose    [128];

	UplinkSnprintf ( stitle, sizeof ( stitle ), "decypher_title %d", pid );
	UplinkSnprintf ( sborder, sizeof ( sborder ), "decypher_border %d", pid );
	UplinkSnprintf ( sprogress, sizeof ( sprogress ), "decypher_progress %d", pid );
	UplinkSnprintf ( sclose, sizeof ( sclose ), "decypher_close %d", pid );	

	EclRegisterMovement ( stitle, x, y, time_ms);
	EclRegisterMovement ( sborder, x + 20, y, time_ms );
	EclRegisterMovement ( sprogress, x + 20, y + 1, time_ms );
	EclRegisterMovement ( sclose, x + 140, y + 1, time_ms );

	EclButtonBringToFront ( stitle );
	EclButtonBringToFront ( sborder );
	EclButtonBringToFront ( sprogress );
	EclButtonBringToFront ( sclose );

}

void Decypher::SetTarget ( UplinkObject *uo, char *uos, int uoi )
{

	/*

		uo  : CypherScreen object (ie the screen interface object)
		uos : Name of button representing data
		uoi : unused

		*/

	if ( status == DECYPHER_OFF ) {

		if ( uo->GetOBJECTID () == OID_CYPHERSCREEN ) {

			CypherScreen *cs = (CypherScreen *) uo;
			UplinkAssert (cs);
			Computer *comp = cs->GetComputer ();
			UplinkAssert (comp);

			Button *button = EclGetButton ( uos );
			UplinkAssert (button);

			MoveTo ( button->x + button->width - 300, button->y + button->height, 1000 );

			int security = game->GetInterface ()->GetRemoteInterface ()->security_level;
			int difficulty = (int)(CYPHER_WIDTH * CYPHER_HEIGHT * g_WorldConfig.ticksBypassCypher * cs->difficulty);
			numticksrequired = NumberGenerator::ApplyVariance ( difficulty, (int)(g_WorldConfig.hackVariance * 100) );
			progress = 0;

			if ( comp->security.IsRunning_Monitor () )
				game->GetWorld ()->GetPlayer ()->GetConnection ()->BeginTrace ();

			int pid = SvbLookupPID ( this );
			char sprogress [128];
			UplinkSnprintf ( sprogress, sizeof ( sprogress ), "decypher_progress %d", pid );
			EclRegisterCaptionChange ( sprogress, "Decyphering..." );

			status = DECYPHER_INPROGRESS;

		}

	}

}

void Decypher::BorderDraw ( Button *button, bool highlighted, bool clicked )
{

	Gfx2d_FillGradientRect ( button->x, button->y, button->width, button->height,
	    /*tl=*/clicked ? ThemeColour ( "ToolClickedA", 0.5f, 0.5f, 0.6f, ALPHA ) : highlighted ? ThemeColour ( "ToolHighlightedA", 0.2f, 0.2f, 0.5f, ALPHA ) : ThemeColour ( "ToolA", 0.2f, 0.2f, 0.4f, ALPHA ),
	    /*tr=*/clicked ? ThemeColour ( "ToolClickedB", 0.7f, 0.7f, 0.6f, ALPHA ) : highlighted ? ThemeColour ( "ToolHighlightedB", 0.5f, 0.5f, 0.6f, ALPHA ) : ThemeColour ( "ToolB", 0.3f, 0.3f, 0.5f, ALPHA ),
	    /*br=*/clicked ? ThemeColour ( "ToolClickedA", 0.5f, 0.5f, 0.6f, ALPHA ) : highlighted ? ThemeColour ( "ToolHighlightedA", 0.2f, 0.2f, 0.5f, ALPHA ) : ThemeColour ( "ToolA", 0.2f, 0.2f, 0.4f, ALPHA ),
	    /*bl=*/clicked ? ThemeColour ( "ToolClickedB", 0.7f, 0.7f, 0.6f, ALPHA ) : highlighted ? ThemeColour ( "ToolHighlightedB", 0.5f, 0.5f, 0.6f, ALPHA ) : ThemeColour ( "ToolB", 0.3f, 0.3f, 0.5f, ALPHA ) );

	if ( highlighted || clicked ) {

		SetThemeColour ( "ToolHighlight", 0.3f, 0.3f, 0.7f );
		border_draw ( button );

	}

}

void Decypher::ProgressDraw ( Button *button, bool highlighted, bool clicked )
{

	UplinkAssert ( button );

	float scale = (float) button->width / 100.0f;
	if ( highlighted ) scale *= 2;

	Gfx2d_FillRect ( button->x, button->y, button->width, button->height );

	int xpos = button->x + 5;
	int ypos = (button->y + button->height / 2) + 3;
		
	SetThemeColour ( "DefaultText", 1.0f, 1.0f, 1.0f );    
    GciDrawText ( xpos, ypos, button->caption, HELVETICA_10 );

}

void Decypher::CloseClick ( Button *button )
{

	int pid;
	char bname [64];
	sscanf ( button->name, "%s %d", bname, &pid );

	SvbRemoveTask ( pid );

}

void Decypher::BorderClick ( Button *button )
{

	int pid;
	char bname [64];
	sscanf ( button->name, "%s %d", bname, &pid );

	game->GetInterface ()->GetTaskManager ()->SetTargetProgram ( pid );

}

void Decypher::Initialise ()
{
}

void Decypher::Tick ( int n )
{

	if ( IsInterfaceVisible () ) {

		int pid = SvbLookupPID ( this );
		char sprogress [128];
		UplinkSnprintf ( sprogress, sizeof ( sprogress ), "decypher_progress %d", pid );

		if ( status == DECYPHER_OFF ) {

			// Not decyphering - look for a new target


		}
		else if ( status == DECYPHER_INPROGRESS ) {

			// Make sure we are still looking at the
			// same interface screen

			RemoteInterfaceScreen *ris = game->GetInterface ()->GetRemoteInterface ()->GetInterfaceScreen ();
			UplinkAssert (ris);

			if ( ris->ScreenID () != SCREEN_CYPHERSCREEN ) {
				SvbRemoveTask ( this );
				// WARNING - this has now been deleted
				return;
			}

			CypherScreenInterface *csi = (CypherScreenInterface *) ris;
				
			progress += (int)(n * version);

			UplinkAssert ( EclGetButton ( sprogress ) );
			EclGetButton ( sprogress )->width = (int)(120 * ( (float) progress / (float) numticksrequired ));
			EclDirtyButton ( sprogress );

			if ( progress >= numticksrequired ) {

				// Finished

				while ( csi->NumUnLocked () > 0 )
					csi->CypherLock ();

				status = DECYPHER_FINISHED;

			}
			else {

				int percentagedone = (int)(100.0f * (float) progress / (float) numticksrequired);

				while ( 100.0 * (float) csi->NumLocked () / (float) (CYPHER_WIDTH*CYPHER_HEIGHT) <= percentagedone )
					csi->CypherLock ();

			}
			
		}
		else if ( status == DECYPHER_FINISHED ) {

			SvbRemoveTask ( this );
			return;

		}

	}

}

void Decypher::CreateInterface ()
{

	if ( !IsInterfaceVisible () ) {

		int pid = SvbLookupPID ( this );
		
		char stitle    [128];
		char sborder   [128];
		char sprogress [128];
		char sclose    [128];

		UplinkSnprintf ( stitle, sizeof ( stitle ), "decypher_title %d", pid );
		UplinkSnprintf ( sborder, sizeof ( sborder ), "decypher_border %d", pid );
		UplinkSnprintf ( sprogress, sizeof ( sprogress ), "decypher_progress %d", pid );
		UplinkSnprintf ( sclose, sizeof ( sclose ), "decypher_close %d", pid );	

		EclRegisterButton ( 265, 450, 20, 15, "", "Decypher", stitle );
		button_assignbitmap ( stitle, "software/dec.tif" );

		// Fix for decypher unpickability by NeoThermic

		EclRegisterButton ( 285, 450, 120, 15, "", "", sborder );
		EclRegisterButtonCallbacks ( sborder, BorderDraw, BorderClick, button_click, button_highlight );

		EclRegisterButton ( 285, 450, 120, 13, "Select target", "Shows the progress of the decypher", sprogress );
		EclRegisterButtonCallbacks ( sprogress, ProgressDraw, BorderClick, button_click, button_highlight );		

		EclRegisterButton ( 405, 450, 13, 13, "", "Close the Decypher (and stop)", sclose );		
		button_assignbitmaps ( sclose, "close.tif", "close_h.tif", "close_c.tif" );
		EclRegisterButtonCallback ( sclose, CloseClick );
		
	}

}

void Decypher::RemoveInterface ()
{

	if ( IsInterfaceVisible () ) {

		int pid = SvbLookupPID ( this );

		char stitle    [128];
		char sborder   [128];
		char sprogress [128];
		char sclose    [128];

		UplinkSnprintf ( stitle, sizeof ( stitle ), "decypher_title %d", pid );
		UplinkSnprintf ( sborder, sizeof ( sborder ), "decypher_border %d", pid );
		UplinkSnprintf ( sprogress, sizeof ( sprogress ), "decypher_progress %d", pid );
		UplinkSnprintf ( sclose, sizeof ( sclose ), "decypher_close %d", pid );	

		EclRemoveButton ( stitle );
		EclRemoveButton ( sborder );
		EclRemoveButton ( sprogress );
		EclRemoveButton ( sclose );

	}

}

void Decypher::ShowInterface ()
{

	if ( !IsInterfaceVisible () ) CreateInterface ();

	int pid = SvbLookupPID ( this );

	char stitle    [128];
	char sborder   [128];
	char sprogress [128];
	char sclose    [128];

	UplinkSnprintf ( stitle, sizeof ( stitle ), "decypher_title %d", pid );
	UplinkSnprintf ( sborder, sizeof ( sborder ), "decypher_border %d", pid );
	UplinkSnprintf ( sprogress, sizeof ( sprogress ), "decypher_progress %d", pid );
	UplinkSnprintf ( sclose, sizeof ( sclose ), "decypher_close %d", pid );	

	EclButtonBringToFront ( stitle );
	EclButtonBringToFront ( sborder );
	EclButtonBringToFront ( sprogress );
	EclButtonBringToFront ( sclose );

}

bool Decypher::IsInterfaceVisible ()
{

	int pid = SvbLookupPID ( this );

	char stitle [128];
	UplinkSnprintf ( stitle, sizeof ( stitle ), "decypher_border %d", pid );
	
	return ( EclGetButton (stitle) != NULL );

}
