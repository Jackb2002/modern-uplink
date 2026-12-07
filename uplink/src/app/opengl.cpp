// -*- tab-width:4; c-file-style:"cc-mode" -*- 
/*

	All generic OpenGL code goes in here
	i.e mouse handler, keyboard handler, idle function etc

  */

#include "stdafx.h"

#include <SDL2/SDL.h>

#include "tosser.h"
#include "eclipse.h"
#include "vanbakel.h"
#include "gucci.h"
#include "soundgarden.h"

#include "options/options.h"

#include "app/app.h"
#include "app/opengl.h"
#include "app/globals.h"
#include "app/opengl_interface.h"
#include "app/miscutils.h"

#include "mainmenu/mainmenu.h"
#include "mainmenu/mainmenuscreen.h"

#include "view/view.h"

#include "game/game.h"

#include "interface/interface.h"
#include "interface/scrollbox.h"
#include "interface/localinterface/localinterface.h"
#include "interface/localinterface/hud_interface.h"
#include "interface/localinterface/irc_interface.h"
#include "interface/remoteinterface/remoteinterface.h"
#include "interface/taskmanager/taskmanager.h"
#include "interface/taskmanager/uplinktask.h"
#include "interface/localinterface/cmdpalette.h"

#include "world/world.h"
#include "world/player.h"

#ifdef __APPLE__
#include <sys/sysctl.h>
#include <unistd.h>
static bool IsDebuggerAttached ()
{
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid() };
    struct kinfo_proc info = {};
    size_t size = sizeof(info);
    sysctl(mib, 4, &info, &size, nullptr, 0);
    return (info.kp_proc.p_flag & P_TRACED) != 0;
}
#elif defined(WIN32)
#include <windows.h>
static bool IsDebuggerAttached () { return IsDebuggerPresent() != FALSE; }
#else
static bool IsDebuggerAttached () { return false; }
#endif

#include "mmgr.h"

//#define  DRAWMOUSE

// ============================================================================
// Local function definitions


local void init(void);
local void keyboard(unsigned char, int, int);
local void specialkeyboard(int, int, int);
local void mouse(int,int,int,int);
local void mousemove(int,int);
local void passivemouse(int,int);
local void resize(int, int);
local void drawcube(int, int, int);
local void idle(void);

local int lastidleupdate = 0;
local int mouseX = 0;
local int mouseY = 0;

// ============================================================================


void opengl_initialise (int argc, char **argv)
{

	bool debugging = false;
	if ( app->GetOptions ()->IsOptionEqualTo ( "game_debugstart", 1 ) )
		debugging = true;

	int screenWidth = app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" );
	int screenHeight = app->GetOptions ()->GetOptionValue ( "graphics_screenheight" );
	bool runFullScreen = app->GetOptions ()->IsOptionEqualTo ( "graphics_fullscreen", 1 ) &&
						!app->GetOptions ()->IsOptionEqualTo ( "graphics_safemode", 1 );
	int screenDepth = app->GetOptions ()->GetOptionValue ( "graphics_screendepth" );
    int screenRefresh = app->GetOptions ()->GetOptionValue ( "graphics_screenrefresh" );

	int graphics_flags = GCI_DOUBLE | 
	                     GCI_RGB | 
	                     (runFullScreen ? GCI_FULLSCREEN : 0) |
	                     (debugging ? GCI_DEBUGSTART : 0);

	char *errorMessageInitLib = GciInitGraphicsLibrary ( graphics_flags );
	if ( errorMessageInitLib ) {
		UplinkAbort ( errorMessageInitLib );
	}

	if ( runFullScreen ) {
		SDL_DisplayMode dm;
		if ( SDL_GetDesktopDisplayMode ( 0, &dm ) == 0 ) {
			screenWidth = dm.w;
			screenHeight = dm.h;
			app->GetOptions ()->SetOptionValue ( "graphics_screenwidth", screenWidth );
			app->GetOptions ()->SetOptionValue ( "graphics_screenheight", screenHeight );
		}
	} else {
#ifdef __APPLE__
		// On macOS, cap the window to the usable display area (excludes menu bar/dock).
		// For windowed mode, any size is valid — skip SDL display-mode snapping which
		// would pick a physical Retina pixel mode (e.g. 1470x956) instead of what we asked for.
		SDL_Rect usable;
		if ( SDL_GetDisplayUsableBounds ( 0, &usable ) == 0 ) {
			if ( screenWidth  > usable.w ) screenWidth  = usable.w;
			if ( screenHeight > usable.h ) screenHeight = usable.h;
		}
		app->GetOptions ()->SetOptionValue ( "graphics_screenwidth",  screenWidth  );
		app->GetOptions ()->SetOptionValue ( "graphics_screenheight", screenHeight );
#else
		GciScreenMode *mode = GciGetClosestScreenMode ( screenWidth, screenHeight );
		if ( mode->w != screenWidth || mode->h != screenHeight ) {
			app->GetOptions ()->SetOptionValue ( "graphics_screenwidth", mode->w );
			app->GetOptions ()->SetOptionValue ( "graphics_screenheight", mode->h );
			screenWidth = mode->w;
			screenHeight = mode->h;
		}
		delete mode;
#endif
	}

	// UI scale: graphics_uiscale is a percentage (100 = one game pixel per
	// screen pixel). 0 means automatic, which only kicks in for fullscreen.
	int uiScalePercent = app->GetOptions ()->GetOptionValue ( "graphics_uiscale" );
	if ( uiScalePercent != 0 && ( uiScalePercent < 100 || uiScalePercent > 400 ) )
		uiScalePercent = 0;

	// Windowed: the option size is the layout size, the window is that times the scale
	int windowWidth = screenWidth;
	int windowHeight = screenHeight;
	if ( !runFullScreen && uiScalePercent > 100 ) {
		windowWidth  = screenWidth  * uiScalePercent / 100;
		windowHeight = screenHeight * uiScalePercent / 100;
		SDL_Rect usable;
		if ( SDL_GetDisplayUsableBounds ( 0, &usable ) == 0 ) {
			if ( windowWidth  > usable.w ) windowWidth  = usable.w;
			if ( windowHeight > usable.h ) windowHeight = usable.h;
		}
	}

	char *errorMessageInit = GciInitGraphics( "uplink",
			 graphics_flags, 
			 windowWidth, windowHeight,
			 screenDepth, screenRefresh,
			 argc, argv );
	if ( errorMessageInit ) {
		UplinkAbort ( errorMessageInit );
	}

	if ( runFullScreen ) {

		// Size the layout from the real pixel count of the display, so that the
		// game's own coordinates shrink and SDL scales them back up.
		int drawableW, drawableH;
		GciGetDrawableSize ( &drawableW, &drawableH );
		if ( drawableW > 0 && drawableH > 0 ) {

			float uiScale = uiScalePercent / 100.0f;
			if ( uiScalePercent == 0 ) {
				// Automatic: aim for roughly 768 logical lines, in 25% steps,
				// so 1080p gets 125%, 1440p 175% and 4K 275%.
				uiScale = (int) ( drawableH / 768.0f * 4.0f ) / 4.0f;
			}
			// Never squeeze the layout below 800x600, the smallest size the UI lays out well at
			float maxScaleW = drawableW / 800.0f;
			float maxScaleH = drawableH / 600.0f;
			if ( uiScale > maxScaleW ) uiScale = maxScaleW;
			if ( uiScale > maxScaleH ) uiScale = maxScaleH;
			if ( uiScale < 1.0f ) uiScale = 1.0f;

			screenWidth  = (int) ( drawableW / uiScale );
			screenHeight = (int) ( drawableH / uiScale );
			app->GetOptions ()->SetOptionValue ( "graphics_screenwidth", screenWidth );
			app->GetOptions ()->SetOptionValue ( "graphics_screenheight", screenHeight );

			if ( debugging ) printf ( "UI scale %.2f: drawable %dx%d, layout %dx%d\n",
			                          uiScale, drawableW, drawableH, screenWidth, screenHeight );
		}

	}

	GciSetLogicalScreenSize ( screenWidth, screenHeight );
	Gfx2d_SetScreenSize ( screenWidth, screenHeight );

	// The layout size may have changed since Init_Options set this
	SetWindowScaleFactor ( screenWidth / 640.0f, screenHeight / 480.0f );

	if ( debugging ) printf ( "Initialising OpenGL...\n" );
	init();
	if ( debugging ) printf ( "Finished initialising OpenGL.\n" );
	

	if ( debugging ) printf ( "Now registering callback functions..." );
    setcallbacks ();
    if ( debugging ) printf ( "done\n ");

}

void opengl_run ()
{

	GciMainLoop ();

}

void opengl_close ()
{

	GciRestoreScreenSize ();

}

#ifdef WIN32

bool opengl_isSoftwareRendering ()
{

    char path_opengl32_dll[256];
    UplinkSnprintf ( path_opengl32_dll, sizeof ( path_opengl32_dll ), "%sopengl32.dll", app->path );

	return DoesFileExist ( path_opengl32_dll );

}

bool opengl_setSoftwareRendering ( bool softwareRendering )
{

    char path_opengl32_dll[256];
    UplinkSnprintf ( path_opengl32_dll, sizeof ( path_opengl32_dll ), "%sopengl32.dll", app->path );
    char path_opengl32_dll_bak[256];
    UplinkSnprintf ( path_opengl32_dll_bak, sizeof ( path_opengl32_dll_bak ), "%sopengl32.dll.bak", app->path );

    char new_path_opengl32_dll[256];
    UplinkSnprintf ( new_path_opengl32_dll, sizeof ( new_path_opengl32_dll ), "%sopengl32.dll", app->userpath );

	if ( softwareRendering ) {
		if ( !DoesFileExist ( path_opengl32_dll ) ) {
			if ( DoesFileExist ( path_opengl32_dll_bak ) && CopyFilePlain ( path_opengl32_dll_bak, path_opengl32_dll ) ) {
				return true;
			}
		}
		else {
			return true;
		}
	}
	else {
		if ( !DoesFileExist ( path_opengl32_dll ) ) {
			return true;
		}
		else {
			if ( !DoesFileExist ( path_opengl32_dll_bak ) ) {
				CopyFilePlain ( path_opengl32_dll, path_opengl32_dll_bak );
			}
			if ( RemoveFile( path_opengl32_dll ) ) {
				return true;
			}
			else {
				RemoveFile( new_path_opengl32_dll );
				if ( MoveFile( path_opengl32_dll, new_path_opengl32_dll ) != 0 ) {
					return true;
				}
			}
		}
	}

	return false;

}

#endif

local void init(void)
{
    EclReset ( app->GetOptions ()->GetOptionValue ("graphics_screenwidth"),
			   app->GetOptions ()->GetOptionValue ("graphics_screenheight") );
	EclRegisterClearDrawFunction      ( clear_draw );
	EclRegisterDefaultButtonCallbacks ( button_draw, NULL, button_click, button_highlight );
	EclRegisterSuperHighlightFunction ( 3, superhighlight_draw );

	if ( app->GetOptions ()->GetOption ("graphics_buttonanimations") &&
		 app->GetOptions ()->GetOption ("graphics_buttonanimations")->value == 0 ) {

		EclDisableAnimations ();

	}

	if ( app->GetOptions ()->GetOption ("graphics_fasterbuttonanimations") &&
		 app->GetOptions ()->GetOption ("graphics_fasterbuttonanimations")->value != 0 ) {

		EclEnableFasterAnimations ();

	}

}

void display(void)
{

    if ( app->Closed () ) return;

	if ( !GciAppVisible () ) return;

	/*

	// 
	// If the display was damaged (eg by other window activity)
	// Then we need to blank and both buffers now
	//

	static bool firsttime = true;
	if (firsttime) {
		firsttime = false;
		EclDirtyRectangle ( 0, 0, app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" ), 
								  app->GetOptions ()->GetOptionValue ( "graphics_screenheight" ) );
	}

	if (GciLayerDamaged())
		EclDirtyRectangle ( 0, 0, app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" ), 
								  app->GetOptions ()->GetOptionValue ( "graphics_screenheight" ) );

	//
	// If safe mode redraw EVERYTHING
	//

	int numFlips = 2;
	if ( //numFlips == 1 ||
		app->GetOptions ()->IsOptionEqualTo ( "graphics_safemode", 1 ) ) {
		EclDirtyRectangle ( 0, 0, app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" ), 
								  app->GetOptions ()->GetOptionValue ( "graphics_screenheight" ) );
	}

	//
	// Draw the world into both buffers
	//


	for ( int i = 0; i < numFlips; ++i ) {

	*/

		//  Draw the Eclipse buttons

		EclClearRectangle ( 0, 0, app->GetOptions ()->GetOptionValue ( "graphics_screenwidth" ),
								  app->GetOptions ()->GetOptionValue ( "graphics_screenheight" ) );

		EclDrawAllButtons ();

		GciSwapBuffers();

	////For speed testing
	//inter2 = (int) ( EclGetAccurateTime () * 100 );
	//counter++;
	////if ( counter % 5 == 0 ) {
	//	FILE *debugfile = fopen("c:/uplink_time.txt", "a");
	//	if ( debugfile ) {
	//		fprintf(debugfile, "Total Draw: %d\n", inter2 - inter1);
	//		fclose(debugfile);
	//	}
	////}

	/*

	//
	// Finished drawing to the two buffers - clear all dirty areas
	//

	EclDirtyClear ();

	*/

}


void keyboard(unsigned char key, int x, int y)
{

    if ( app->Closed () ) return;

    // The command palette takes all typing while it's open
    if ( CommandPalette::KeyPressed ( key ) ) return;

	if ( key == 13 ) {									// ======== Return key

      	bool returned = false;

        if ( game->IsRunning () ) 
        {
            if ( game->GetInterface ()->GetLocalInterface ()->InScreen() != SCREEN_NONE &&
                 game->GetInterface ()->GetLocalInterface ()->GetInterfaceScreen ()->ScreenID () == SCREEN_IRC )
                returned = ((IRCInterface *) game->GetInterface ()->GetLocalInterface ()->GetInterfaceScreen ())->ReturnKeyPressed ();
            else
			    returned = game->GetInterface ()->GetRemoteInterface ()->GetInterfaceScreen ()->ReturnKeyPressed ();
        }
		else if ( app->GetMainMenu ()->InScreen () != MAINMENU_UNKNOWN )
			returned = app->GetMainMenu ()->GetMenuScreen ()->ReturnKeyPressed ();

	    if ( !returned ) {

		    // Pass the key press on to the box under the mouse
		    char *name = EclGetHighlightedButton ();
		    if ( EclIsButtonEditable (name) ) 
			    textbutton_keypress ( EclGetButton (name), key );

	    }

	}
    else if ( key == 27 ) {                             // ======== Esc key

		char *name = EclGetHighlightedButton ();

        if ( EclIsButtonEditable (name) ) {

            textbutton_keypress ( EclGetButton (name), key );

        }
        else {
        
            if ( game->IsRunning () )
                bool escaped = game->GetInterface ()->GetRemoteInterface ()->GetInterfaceScreen ()->EscapeKeyPressed ();

        }

    }
	else if ( key == 9 ) {								// ========= Tab key
		
        EclHighlightNextEditableButton ();

	}
	else if ( key == 96 ) { // backtick (`)

	    char screenpath [256];
	    UplinkSnprintf ( screenpath, sizeof ( screenpath ), "%sscreenshot.bmp", app->userpath );

		GciSaveScreenshot( screenpath );

	}
    else {

		char *name = EclGetHighlightedButton ();
		if ( EclIsButtonEditable (name) ) 
			textbutton_keypress ( EclGetButton (name), key );

    }

	//GciPostRedisplay();

}

void specialkeyboard (int key, int x, int y)
{

    if ( app->Closed () ) return;

    if ( CommandPalette::SpecialKeyPressed ( key ) ) return;

	switch ( key ) {

		case GCI_KEY_F1:							// Cheat menu

#ifdef CHEATMODES_ENABLED
            if ( game->IsRunning () )
                game->GetInterface ()->GetLocalInterface ()->RunScreen ( SCREEN_CHEATS );
#else
	#ifndef DEMOGAME
		#ifndef WAREZRELEASE								// Prevent cheats from working in the warez release
            if ( IsDebuggerAttached () && game->IsRunning () )
                game->GetInterface ()->GetLocalInterface ()->RunScreen ( SCREEN_CHEATS );
		#endif
	#endif
#endif  
			break;

		case GCI_KEY_F2:							// Command palette
            if ( game->IsRunning () )
                CommandPalette::Toggle ();
			break;

		case GCI_KEY_F9:

			char screenpath [256];
			UplinkSnprintf ( screenpath, sizeof ( screenpath ), "%sscreenshot.bmp", app->userpath );

			GciSaveScreenshot( screenpath );

			break;


#ifndef DEMOGAME

		case GCI_KEY_F12:							// Exit
			if ( game->IsRunning () ) app->SaveGame ( game->GetWorld ()->GetPlayer ()->handle );
			app->Close ();
			break;

#endif
            
	}

	//GciPostRedisplay ();

}

void idle ()
{

    if ( app->Closed () ) return;

	int timesincelastupdate = (int) ( EclGetAccurateTime () - lastidleupdate );

#ifdef WIN32
	if ( timesincelastupdate < 16 )
		Sleep( 16 - timesincelastupdate ); // Play nice with other apps. May cause issues on some systems.
#endif

	//int EclAnimationsRunning();

	////For speed testing
	//static int counter = 0;
	//int inter1, inter2, inter3, inter4;

	//inter1 = (int) ( EclGetAccurateTime () * 100 );
	EclUpdateAllAnimations ();		
	//inter2 = (int) ( EclGetAccurateTime () * 100 );
    SgUpdate ();
	//inter3 = (int) ( EclGetAccurateTime () * 100 );
	app->Update ();
	//inter4 = (int) ( EclGetAccurateTime () * 100 );

	//counter++;
	//if ( counter % 5 == 0 ) {
	//	FILE *debugfile = fopen("c:/uplink_time.txt", "a");
	//	if ( debugfile ) {
	//		fprintf(debugfile, "Total update: %d, %d, %d, %d\n", inter4 - inter1, inter2 - inter1, inter3 - inter2, inter4 - inter3);
	//		fclose(debugfile);
	//	}
	//}

	lastidleupdate = (int) EclGetAccurateTime ();

	//if (EclAnimationsRunning()) 
	//	GciPostRedisplay ();

}

void mouse ( int button, int state, int x, int y )
{

    if ( app->Closed () ) return;

	if ( button == GCI_LEFT_BUTTON && state == GCI_DOWN ) {

		char *name = EclGetButtonAtCoord ( x, y );

		if ( name ) {
			Button *button = EclGetButton ( name );
			if ( button ) button->MouseDown ();			
		}

	}
	else if ( button == GCI_LEFT_BUTTON && state == GCI_UP ) {

		EclUnClickButton ();
        ScrollBox::UnGrabScrollBar();
		//GciPostRedisplay ();

		char *name = EclGetButtonAtCoord ( x, y );
		
		if ( name ) {			
			Button *button = EclGetButton ( name );
			if ( button ) button->MouseUp ();
		}
		else {

			// Clicked on nothing - remove the software menu
			if ( game->IsRunning () && 
				game->GetInterface ()->GetLocalInterface ()->GetHUD ()->si.IsVisibleSoftwareMenu () ) {

				game->GetInterface ()->GetLocalInterface ()->GetHUD ()->si.ToggleSoftwareMenu ();

			}

		}

	}
	else if ( button == GCI_RIGHT_BUTTON && state == GCI_UP ) {

		// Put down any programs that are linked to the cursur

		if ( game->IsRunning () ) 
			game->GetInterface ()->GetTaskManager ()->SetTargetProgram ( -1 );

	}

}

local void mousedraw ( Button *button, bool highlighted, bool clicked )
{

	UplinkAssert (button);

	Gfx2d_SetColor ( 1.0f, 1.0f, 1.0f, 1.0f );
	Gfx2d_SetLineWidth ( 1.0 );
	Gfx2d_DrawLine ( button->x, button->y, button->x + button->width - 1, button->y + button->height - 1 );
	Gfx2d_DrawLine ( button->x, button->y, (int) ( button->x + button->width/1.5 ), button->y );
	Gfx2d_DrawLine ( button->x, button->y, button->x, (int) ( button->y + button->height/1.5 ) );
	Gfx2d_SetLineWidth ( 1.0 );

}

void passivemouse ( int x, int y )
{
    if ( app->Closed () ) return;

	mouseX = x;
	mouseY = y;

    bool showSWMouse = app->GetOptions ()->IsOptionEqualTo ( "graphics_softwaremouse", 1 );

	if ( showSWMouse ) {

		// Draw the mouse

		if ( !EclGetButton ( "mouse" ) ) {
			EclRegisterButton ( 0, 0, 8, 8, "", "mouse" );
			EclRegisterButtonCallbacks ( "mouse", mousedraw, NULL, NULL, NULL );
		}

		EclButtonBringToFront ( "mouse" );
		Button *mouse = EclGetButton ( "mouse" );
		UplinkAssert (mouse);
		EclDirtyRectangle ( mouse->x, mouse->y, mouse->width, mouse->height );
		EclGetButton ( "mouse" )->x = x + 1;
		EclGetButton ( "mouse" )->y = y + 1;
		EclDirtyRectangle ( mouse->x, mouse->y, mouse->width, mouse->height );

	}

	// Look for any buttons under the mouse

	char *name = EclGetButtonAtCoord ( x, y );

	if ( name ) {
		Button *button = EclGetButton ( name );
		if ( button ) button->MouseMove ();			
	}
	else {
		EclUnHighlightButton ();
		tooltip_update ( " " );
		//GciPostRedisplay ();
	}

}

void mousemove(int x, int y)
{

    if ( app->Closed () ) return;

	mouseX = x;
	mouseY = y;

	//Removed by Francois
	//return;

    // Update scroll bars

    if ( ScrollBox::IsGrabInProgress() ) ScrollBox::UpdateGrabScroll();


    bool showSWMouse = app->GetOptions ()->IsOptionEqualTo ( "graphics_softwaremouse", 1 );

	if ( showSWMouse ) {

		// Draw the mouse

		if ( !EclGetButton ( "mouse" ) ) {
			EclRegisterButton ( 0, 0, 8, 8, "", "mouse" );
			EclRegisterButtonCallbacks ( "mouse", mousedraw, NULL, NULL, NULL );
		}

		EclButtonBringToFront ( "mouse" );
		Button *mouse = EclGetButton ( "mouse" );
		UplinkAssert (mouse);
		EclDirtyRectangle ( mouse->x, mouse->y, mouse->width, mouse->height );
		EclGetButton ( "mouse" )->x = x + 1;
		EclGetButton ( "mouse" )->y = y + 1;
		EclDirtyRectangle ( mouse->x, mouse->y, mouse->width, mouse->height );

	}

}

int get_mouseX ()
{

	return mouseX;

}

int get_mouseY ()
{

	return mouseY;

}

void resize(int width, int height)
{
	// SDL_Renderer handles the viewport automatically — nothing to do here.
	(void)width; (void)height;
}

void setcallbacks ()
{
	GciDisplayFunc(display);	
	GciMouseFunc(mouse);
	GciMotionFunc(mousemove);
	GciPassiveMotionFunc(passivemouse);
	GciKeyboardFunc(keyboard);
	GciSpecialFunc(specialkeyboard);
	GciIdleFunc (idle);
	GciReshapeFunc(resize);  
}
