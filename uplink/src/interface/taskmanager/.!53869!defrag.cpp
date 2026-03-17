

#ifdef WIN32
#include <windows.h>
#endif



#include "vanbakel.h"

#include "app/app.h"
#include "app/globals.h"
#include "app/opengl_interface.h"

#include "game/game.h"
#include "game/data/data.h"
#include "game/data/worldconfig.h"

#include "interface/taskmanager/defrag.h"
#include "interface/interface.h"
#include "interface/localinterface/localinterface.h"
#include "interface/localinterface/localinterfacescreen.h"
#include "interface/localinterface/memory_interface.h"

#include "world/world.h"
#include "world/vlocation.h"
#include "world/player.h"
#include "world/computer/computer.h"
#include "world/computer/securitysystem.h"

#include "mmgr.h"


void Defrag::BorderDraw ( Button *button, bool highlighted, bool clicked )
{

	Gfx2d_FillGradientRect ( button->x, button->y, button->width, button->height,
	    /*tl=*/clicked ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.2f, 0.2f, 0.5f, ALPHA} : Gfx2dColor{0.2f, 0.2f, 0.4f, ALPHA},
	    /*tr=*/clicked ? Gfx2dColor{0.7f, 0.7f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : Gfx2dColor{0.3f, 0.3f, 0.5f, ALPHA},
	    /*br=*/clicked ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.2f, 0.2f, 0.5f, ALPHA} : Gfx2dColor{0.2f, 0.2f, 0.4f, ALPHA},
	    /*bl=*/clicked ? Gfx2dColor{0.7f, 0.7f, 0.6f, ALPHA} : highlighted ? Gfx2dColor{0.5f, 0.5f, 0.6f, ALPHA} : Gfx2dColor{0.3f, 0.3f, 0.5f, ALPHA} );

	if ( highlighted || clicked ) {

		Gfx2d_SetColor ( 0.3f, 0.3f, 0.7f, 1.0f );
		border_draw ( button );	

	}

}

void Defrag::ProgressDraw ( Button *button, bool highlighted, bool clicked )
{

	UplinkAssert ( button );

	float scale = (float) button->width / 100.0f;
	if ( highlighted ) scale *= 2;

	Gfx2d_FillRect ( button->x, button->y, button->width, button->height );

	int xpos = button->x + 5;
	int ypos = (button->y + button->height / 2) + 3;
		
	Gfx2d_SetColor ( 1.0f, 1.0f, 1.0f, 1.0f );    
    GciDrawText ( xpos, ypos, button->caption, HELVETICA_10 );

}

void Defrag::GoClick ( Button *button )
{

	int pid;
	char bname [64];
	sscanf ( button->name, "%s %d", bname, &pid );

	Defrag *thistask = (Defrag *) SvbGetTask ( pid );
	UplinkAssert (thistask);

	// Set it going

	thistask->progress = 1;

	int totalmemory = game->GetWorld ()->GetPlayer ()->gateway.databank.GetSize ();
	thistask->ticksrequired = g_WorldConfig.ticksDefrag * totalmemory;
	thistask->ticksdone = 0;
	thistask->currentMemorySlot = -1;
	thistask->firstFreeMemorySlot = -1;
	thistask->nbDataDatabank = game->GetWorld ()->GetPlayer ()->gateway.databank.NumDataFiles ();
  	
}

void Defrag::CloseClick ( Button *button )
{

	int pid;
	char bname [64];
	sscanf ( button->name, "%s %d", bname, &pid );

	Defrag *thistask = (Defrag *) SvbGetTask ( pid );
	UplinkAssert (thistask);

	thistask->StopDefrag ();

	//
	// Now we can shut down

	SvbRemoveTask ( pid );

}

void Defrag::StopDefrag ( )
{

	//
	// Should dump any files in transit to memory now
	// Or they will be lost

	for ( int i = 0; i < transitData.Size(); ++i ) {
	
		DataBank *databank = &(game->GetWorld ()->GetPlayer ()->gateway.databank);
		UplinkAssert (databank);

		Data *data = transitData.GetData (i);
		UplinkAssert (data);

		databank->PutData ( data );

	}
	
	transitData.Empty ();

