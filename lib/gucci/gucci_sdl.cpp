#ifdef USE_SDL

#ifdef WIN32
#include <windows.h>
#else
#include <sys/time.h>
#include <sys/resource.h>
#endif

#include <list>
#include <iostream>

#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "gucci.h"
#include "gucci_internal.h"

using namespace std;

#include "mmgr.h"

#define GciAbs(num) (((num)>0)?(num):-(num))


static SDL_Window   *sdlWindow    = NULL;
SDL_Renderer        *g_sdlRenderer = NULL;
static int screenW = 0, screenH = 0;
static float s_renderScale = 1.0f;

float GciGetRenderScale () { return s_renderScale; }

// Physical pixels per logical pixel, using the same rule SDL applies when
// letterboxing a logical size into the drawable (the smaller axis wins).
static void _GciUpdateRenderScale ()
{
  if ( !g_sdlRenderer || screenW <= 0 || screenH <= 0 ) return;

  int drawableW, drawableH;
  SDL_GetRendererOutputSize(g_sdlRenderer, &drawableW, &drawableH);

  float scaleX = (float)drawableW / screenW;
  float scaleY = (float)drawableH / screenH;
  s_renderScale = (scaleX < scaleY) ? scaleX : scaleY;
  if ( s_renderScale < 1.0f ) s_renderScale = 1.0f;
}

void GciGetDrawableSize ( int *w, int *h )
{
  *w = 0; *h = 0;
  if ( g_sdlRenderer ) SDL_GetRendererOutputSize(g_sdlRenderer, w, h);
}

void GciSetLogicalScreenSize ( int w, int h )
{
  if ( !g_sdlRenderer || w <= 0 || h <= 0 ) return;
  SDL_RenderSetLogicalSize(g_sdlRenderer, w, h);
  screenW = w;
  screenH = h;
  _GciUpdateRenderScale ();
}

static unsigned _GciGetAccurateTime ();

static bool _GciIsInitGraphicsLibrary = false;

static int sdlKeyToGucci(int key)
{
  switch (key) {
  case SDLK_F1: return GCI_KEY_F1;
  case SDLK_F2: return GCI_KEY_F2;
  case SDLK_F3: return GCI_KEY_F3;
  case SDLK_F4: return GCI_KEY_F4;
  case SDLK_F5: return GCI_KEY_F5;
  case SDLK_F6: return GCI_KEY_F6;
  case SDLK_F7: return GCI_KEY_F7;
  case SDLK_F8: return GCI_KEY_F8;
  case SDLK_F9: return GCI_KEY_F9;
  case SDLK_F10: return GCI_KEY_F10;
  case SDLK_F11: return GCI_KEY_F11;
  case SDLK_F12: return GCI_KEY_F12;
  case SDLK_UP: return GCI_KEY_UP;
  case SDLK_DOWN: return GCI_KEY_DOWN;
  default: return 1000 + key;
  }
}

static int sdlButtonToGucci(int button)
{
  switch (button) {
  case SDL_BUTTON_LEFT: return GCI_LEFT_BUTTON;
  case SDL_BUTTON_MIDDLE: return GCI_MIDDLE_BUTTON;
  case SDL_BUTTON_RIGHT: return GCI_RIGHT_BUTTON;
  default: return GCI_UNKNOWN;
  }
}

static int sdlMouseEventToGucci(int eventType)
{
  switch (eventType) {
  case SDL_MOUSEBUTTONDOWN: return GCI_DOWN;
  case SDL_MOUSEBUTTONUP: return GCI_UP;
  default: return GCI_UNKNOWN;
  }
}

char *GciInitGraphicsLibrary ( int graphics_flags )
{
  bool debugging = (graphics_flags & GCI_DEBUGSTART) != 0;

  if ( debugging ) printf ( "Initialising SDL..." );

  // Ask for real pixels on high-DPI Windows displays instead of letting Windows
  // bitmap-stretch a blurry window. The game's UI scale option sizes the UI.
  SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");

#ifdef _DEBUG
  if ((SDL_Init(SDL_INIT_VIDEO|SDL_INIT_NOPARACHUTE)==-1)) {
#else
  if ((SDL_Init(SDL_INIT_VIDEO)==-1)) {
#endif
    char message[] = "Could not initialize SDL: %s.";
    char *errorMessage = NULL;
    const char *sdlErrorMessage = SDL_GetError ();
	size_t sizeErrorMessage = sizeof ( message ) + strlen ( sdlErrorMessage ) + 1;
    errorMessage = new char [ sizeErrorMessage ];
#ifdef WIN32
	_snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#else
	snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#endif
	errorMessage [ sizeErrorMessage - 1 ] = '\0';
	return errorMessage;
  }
  if ( debugging ) printf ( "done\n ");

  _GciIsInitGraphicsLibrary = true;
  return NULL;
}

char *GciInitGraphics( const char *caption, int graphics_flags, int screenWidth, int screenHeight,
		      int screenDepth, int screenRefresh, int argc, char *argv[] )
{
  bool debugging = (graphics_flags & GCI_DEBUGSTART) != 0;
  bool runFullScreen = (graphics_flags & GCI_FULLSCREEN) != 0;

  if (screenDepth == -1)
    screenDepth = 32;

  Uint32 windowFlags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
  if (runFullScreen) windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

  if ( debugging ) printf ( "SDL is now opening a %dx%d window in %d depth ...", screenWidth, screenHeight, screenDepth );

  sdlWindow = SDL_CreateWindow(caption,
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               screenWidth, screenHeight,
                               windowFlags);
  if (sdlWindow == NULL) {
    char message[] = "Could not create SDL window: %s.";
    char *errorMessage = NULL;
    const char *sdlErrorMessage = SDL_GetError ();
	size_t sizeErrorMessage = sizeof ( message ) + strlen ( sdlErrorMessage ) + 1;
    errorMessage = new char [ sizeErrorMessage ];
#ifdef WIN32
	_snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#else
	snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#endif
	errorMessage [ sizeErrorMessage - 1 ] = '\0';
	return errorMessage;
  }

  // Nearest-neighbor must be set before renderer creation to take effect
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

  g_sdlRenderer = SDL_CreateRenderer(sdlWindow, -1, SDL_RENDERER_ACCELERATED);
  if (g_sdlRenderer == NULL) {
    char message[] = "Could not create SDL renderer: %s.";
    char *errorMessage = NULL;
    const char *sdlErrorMessage = SDL_GetError ();
	size_t sizeErrorMessage = sizeof ( message ) + strlen ( sdlErrorMessage ) + 1;
    errorMessage = new char [ sizeErrorMessage ];
#ifdef WIN32
	_snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#else
	snprintf ( errorMessage, sizeErrorMessage, message, sdlErrorMessage );
#endif
	errorMessage [ sizeErrorMessage - 1 ] = '\0';
	return errorMessage;
  }

  // Use the logical resolution for all rendering; SDL scales to the actual
  // drawable size (handles window resize and HiDPI automatically).
  GciSetLogicalScreenSize(screenWidth, screenHeight);

  int drawableW, drawableH;
  SDL_GetRendererOutputSize(g_sdlRenderer, &drawableW, &drawableH);

  if ( debugging ) printf ( "done\n ");
  if ( debugging ) printf ( "SDL set actual video mode with window size %dx%d and drawable size %dx%d.\n", screenWidth, screenHeight, drawableW, drawableH );
  if ( debugging ) printf ( "SDL is now changing the window caption and diverse settings ...");

  // SDL2: caption already set via SDL_CreateWindow; key repeat is on by default
  SDL_StartTextInput();

  if ( debugging ) printf ( "done\n ");

  return NULL;
}


extern int gci_defaultfont; // The default Gucci style

void GciFallbackDrawText ( int x, int y, char *text, int STYLE )
{
  static bool inside = false;

  if (!inside) {
    inside = true;
    GciDrawText(x, y, text, gci_defaultfont);
    inside = false;
  }
  else {
    abort();
  }
}

int GciFallbackTextWidth ( char *text, int STYLE )
{
  static bool inside = false;

  if (!inside) {
    inside = true;
    int result = GciTextWidth(text, gci_defaultfont);
    inside = false;
	return result;
  }
  else {
    abort();
    return 0;
  }
}

#define GUCCI_FUNC(Function) \
static Gci##Function##FuncT *gci##Function##HandlerP = 0; \
void Gci##Function##Func( Gci##Function##FuncT * f) \
{ \
    gci##Function##HandlerP = f; \
}

GUCCI_FUNC(Display);
GUCCI_FUNC(Motion);
GUCCI_FUNC(PassiveMotion);
GUCCI_FUNC(Keyboard);
GUCCI_FUNC(Idle);
GUCCI_FUNC(Reshape);
GUCCI_FUNC(Mouse);
GUCCI_FUNC(Special);

static bool gciRedisplay = true;
static bool displayDamaged = false;
static bool finished = false;

bool GciLayerDamaged()
{
  return displayDamaged;
}

void GciSwapBuffers()
{
  SDL_RenderPresent(g_sdlRenderer);
  displayDamaged = false;
}

void GciPostRedisplay()
{
  gciRedisplay = displayDamaged = true;
}

class Callback {
public:
  Callback(unsigned duration, GciCallbackT *callback, int value)
    : callback(callback), value(value)
  {
    expiryTime = SDL_GetTicks() + duration;
  };

  bool expired() {
    return SDL_GetTicks() > expiryTime;
  };

  void invoke();

private:
  GciCallbackT *callback;
  int value;
  unsigned expiryTime;
};

typedef list<Callback *> TimerList;
static TimerList timerEvents;

static void GciProcessTimerEvents()
{
  for (TimerList::iterator i = timerEvents.begin(); i != timerEvents.end(); ) {
    Callback *c = *i;
    if (c->expired()) {
      i = timerEvents.erase(i);
      c->invoke();
      delete c;
    }
    else
      i++;
  }
}

void Callback::invoke()
{
  (*callback)(value);
};

void GciTimerFunc(unsigned int millis, GciCallbackT *callback, int value)
{
  timerEvents.push_back(new Callback(millis, callback, value));
}

void GciMainLoop()
{
  finished = false;

  unsigned lastFrameTime = _GciGetAccurateTime();
  unsigned frameRate = 35;
  unsigned framePeriod = 1000 / frameRate;

  while (!finished) {
    if (gciDisplayHandlerP)
	(*gciDisplayHandlerP)();

    SDL_Event event;

    /* Check for events */
    while(SDL_PollEvent(&event) && !finished){
      switch(event.type){
      case SDL_KEYDOWN: {
	int x, y;
	SDL_GetMouseState(&x, &y);

	// SDL2: use the scancode/sym for special keys; printable chars come via SDL_TEXTINPUT
	SDL_Keycode sym = event.key.keysym.sym;
	bool isSpecial = (sym >= SDLK_F1 && sym <= SDLK_F12) || sym == SDLK_UP || sym == SDLK_DOWN;

	if (isSpecial) {
	  if (gciSpecialHandlerP)
	    (*gciSpecialHandlerP)(sdlKeyToGucci(sym), x, y);
	} else {
	  // Control characters not delivered by SDL_TEXTINPUT — map to ASCII
	  char ch = 0;
	  switch (sym) {
	    case SDLK_BACKSPACE: ch = '\b';  break;
	    case SDLK_DELETE:    ch = 127;   break;
	    case SDLK_RETURN:    ch = '\r';  break;
	    case SDLK_KP_ENTER:  ch = '\r';  break;
	    case SDLK_ESCAPE:    ch = 27;    break;
	    case SDLK_TAB:       ch = '\t';  break;
	    default: break;
	  }
	  if (ch && gciKeyboardHandlerP)
	    (*gciKeyboardHandlerP)(ch, x, y);
	}
	// printable input is handled by SDL_TEXTINPUT below
      }
	break;
      case SDL_TEXTINPUT: {
	int x, y;
	SDL_GetMouseState(&x, &y);
	// SDL_TEXTINPUT gives UTF-8; pass first byte as ascii for the game
	unsigned char ch = (unsigned char)event.text.text[0];
	if (ch && gciKeyboardHandlerP)
	  (*gciKeyboardHandlerP)(ch, x, y);
      }
	break;
      case SDL_MOUSEMOTION:
	if (gciMotionHandlerP) {
	  	  (*gciMotionHandlerP)(event.motion.x, event.motion.y);
	}
	if (gciPassiveMotionHandlerP) {
	  (*gciPassiveMotionHandlerP)(event.motion.x, event.motion.y);
	}
	break;
      case SDL_MOUSEBUTTONDOWN:
      case SDL_MOUSEBUTTONUP:
	if (gciMouseHandlerP) {
	  (*gciMouseHandlerP)(sdlButtonToGucci(event.button.button),
			      sdlMouseEventToGucci(event.button.type),
			      event.button.x,
			      event.button.y);
	}
	break;
      case SDL_QUIT:
	finished = true;
	break;
      case SDL_WINDOWEVENT:
	if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
	  // Fonts check GciGetRenderScale() and re-rasterise when it changes
	  _GciUpdateRenderScale ();
	}
	if (event.window.event == SDL_WINDOWEVENT_EXPOSED ||
	    event.window.event == SDL_WINDOWEVENT_RESIZED ||
	    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
	  displayDamaged = true;
	}
	break;
      default:
	break;
      }
    }

	if ( !finished ) {
		GciProcessTimerEvents();

		if (gciIdleHandlerP)
		  (*gciIdleHandlerP)();
	}
  }
}

void GciRestoreScreenSize()
{
  if ( _GciIsInitGraphicsLibrary && SDL_WasInit(SDL_INIT_VIDEO) ) {
    if (g_sdlRenderer) { SDL_DestroyRenderer(g_sdlRenderer); g_sdlRenderer = NULL; }
    if (sdlWindow) { SDL_DestroyWindow(sdlWindow); sdlWindow = NULL; }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
  }
  _GciIsInitGraphicsLibrary = false;
  finished = true;
}

void GciStoreScreenSize ()
{
}

bool GciSetScreenSize ( int width, int height,
                        int bpp, int refresh )
{
  return true;
}

void GciResizeGlut ( int width, int height )
{
}

void GciRestoreGlut()
{
}

static unsigned _GciGetAccurateTime ()
{

#ifdef WIN32

	static bool supportsHighResTime = false;
	static bool initted = false;

	static LARGE_INTEGER frequency;
	static LARGE_INTEGER firstPerformanceCount;
	static DWORD firstTickCount = 0;

	if ( !initted ) {
		initted = true;

		if ( QueryPerformanceFrequency ( &frequency ) &&
		     QueryPerformanceCounter ( &firstPerformanceCount ) ) {

			supportsHighResTime = true;
		}
		else {
			firstTickCount = GetTickCount();
		}
	}

	if ( supportsHighResTime ) {
		LARGE_INTEGER performanceCount;
		QueryPerformanceCounter ( &performanceCount );

		return (unsigned) ( 1000 * ( performanceCount.QuadPart - firstPerformanceCount.QuadPart ) / frequency.QuadPart );
	}
	else {
		return GetTickCount() - firstTickCount;
	}

#else

	// Unix/macOS version

	static bool initted = false;
	static struct timeval startTime;
	struct timeval tv;

	if (!initted) {
		initted = true;
		gettimeofday(&startTime, NULL);
		return 0;
	}

	gettimeofday(&tv, NULL);

	long diff_usec = tv.tv_usec - startTime.tv_usec;
	if (diff_usec < 0) {
		diff_usec += 1000000;
		tv.tv_sec --;
	}
	long diff_sec = tv.tv_sec - startTime.tv_sec;

	return 1000 * diff_sec + diff_usec / 1000;

#endif

}


GciScreenModeList *GciListScreenModes() {

	GciScreenModeList *resolutions = new DArray<GciScreenMode *>;

	// SDL2: use SDL_GetNumDisplayModes / SDL_GetDisplayMode
	int numModes = SDL_GetNumDisplayModes(0);
	for (int i = 0; i < numModes; ++i) {
		SDL_DisplayMode mode;
		if (SDL_GetDisplayMode(0, i, &mode) == 0) {
			if (mode.w >= 640 && mode.h >= 480) {
				GciScreenMode *newMode = new GciScreenMode;
				newMode->w = mode.w;
				newMode->h = mode.h;
				resolutions->PutData( newMode );
			}
		}
	}

	return resolutions;
}

GciScreenMode *GciGetClosestScreenMode ( int width, int height ) {

	GciScreenMode *newMode = new GciScreenMode;
	newMode->w = width;
	newMode->h = height;

	int numModes = SDL_GetNumDisplayModes(0);
	int curdeltaW = -1, curdeltaH = -1;
	for (int i = 0; i < numModes; ++i) {
		SDL_DisplayMode mode;
		if (SDL_GetDisplayMode(0, i, &mode) == 0) {
			int deltaW = GciAbs ( width  - mode.w );
			int deltaH = GciAbs ( height - mode.h );
			if ( curdeltaW == -1 || curdeltaH == -1 || ( deltaW + deltaH ) < ( curdeltaW + curdeltaH ) ) {
				curdeltaW = deltaW;
				curdeltaH = deltaH;
				newMode->w = mode.w;
				newMode->h = mode.h;
			}
		}
	}

	return newMode;
}

void GciDeleteScreenModeArrayData(GciScreenModeList *modes) {

	if (modes == NULL) return;

	for ( int i = 0; i < modes->Size(); ++i )
		if ( modes->ValidIndex( i ) )
			if ( modes->GetData( i ) )
				delete modes->GetData( i );
	modes->Empty();
}

void GciSaveScreenshot( const char * file ) {

	int w = screenW;
	int h = screenH;

	SDL_Surface *temp = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 24,
#if SDL_BYTEORDER == SDL_LIL_ENDIAN
	0x000000FF, 0x0000FF00, 0x00FF0000, 0
#else
	0x00FF0000, 0x0000FF00, 0x000000FF, 0
#endif
	);
	if (temp == NULL)
		return;

	if (SDL_RenderReadPixels(g_sdlRenderer, NULL, temp->format->format,
	                         temp->pixels, temp->pitch) != 0) {
		SDL_FreeSurface(temp);
		return;
	}

	SDL_SaveBMP(temp, file);
	SDL_FreeSurface(temp);
	return;
}

bool GciAppVisible ()
{
	if (sdlWindow == NULL) return false;
	Uint32 flags = SDL_GetWindowFlags(sdlWindow);
	return (flags & SDL_WINDOW_SHOWN) != 0;
}

#endif // USE_SDL
