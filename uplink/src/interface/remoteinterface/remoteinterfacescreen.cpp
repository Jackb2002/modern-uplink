// RemoteInterfaceScreen.cpp: implementation of the RemoteInterfaceScreen class.
//
//////////////////////////////////////////////////////////////////////

#ifdef WIN32
#include <windows.h>
#endif

#include <GL/gl.h>

#include "gucci.h"

#include "app/globals.h"
#include "app/app.h"
#include "app/miscutils.h"
#include "app/opengl_interface.h"

#include "options/options.h"

#include "game/game.h"

#include "interface/interface.h"
#include "interface/remoteinterface/remoteinterface.h"
#include "interface/remoteinterface/remoteinterfacescreen.h"

#include "mmgr.h"


RemoteInterfaceScreen::RemoteInterfaceScreen()
{
	cs = NULL;
}

RemoteInterfaceScreen::~RemoteInterfaceScreen()
{
}

void RemoteInterfaceScreen::DrawMainTitle ( Button *button, bool highlighted, bool clicked )
{

	Gfx2d_SetClipRect ( button->x, button->y, button->width, button->height );


    SetColour ( "MenuText" );
    int ypos = (button->y + button->height / 2) + 5;
	GciDrawText ( button->x, ypos, button->caption, HELVETICA_18 );


	Gfx2d_ClearClipRect ();

}

void RemoteInterfaceScreen::DrawSubTitle ( Button *button, bool highlighted, bool clicked )
{

	Gfx2d_SetClipRect ( button->x, button->y, button->width, button->height );

	
	SetColour ( "DefaultText" );
	int ypos = (button->y + button->height / 2) + 5;
	GciDrawText ( button->x, ypos, button->caption, HELVETICA_12 );


	Gfx2d_ClearClipRect ();

}

bool RemoteInterfaceScreen::ReturnKeyPressed ()
{

	return false;

}

bool RemoteInterfaceScreen::EscapeKeyPressed ()
{

    return false;

}

void RemoteInterfaceScreen::Create ()
{

	if ( cs ) Create ( cs );
	else printf ( "Error : RemoteInterfaceScreen::Create, cs==NULL, ScreenID=%d\n", ScreenID () );

}

void RemoteInterfaceScreen::Create ( ComputerScreen *newcs )
{

	cs = newcs;

}

void RemoteInterfaceScreen::Remove ()
{
}

void RemoteInterfaceScreen::Update ()
{
}

bool RemoteInterfaceScreen::IsVisible ()
{
	return false;
}

ComputerScreen *RemoteInterfaceScreen::GetComputerScreen ()
{

	UplinkAssert ( cs );
	return cs;

}

int RemoteInterfaceScreen::ScreenID ()
{

	return 0;

}

RemoteInterfaceScreen *RemoteInterfaceScreen::GetInterfaceScreen ( int screenID )
{

	RemoteInterfaceScreen *result = game->GetInterface ()->GetRemoteInterface ()->GetInterfaceScreen ();
	UplinkAssert ( result );
	UplinkAssert ( screenID == result->ScreenID () );
	return result;

}

