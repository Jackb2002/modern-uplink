#ifdef WIN32
#include <windows.h>
#endif

#include <stdio.h>
#include <math.h>
#include <map>
#include <string>

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "gucci.h"
#include "gucci_internal.h"
#include "gfx2d.h"
#include "tosser.h"

extern SDL_Renderer *g_sdlRenderer;

using namespace std;

#include "mmgr.h"


static map<int, TTF_Font *> fonts;
static bool s_ttfInited = false;

// Remember how each font was requested so it can be re-rasterised when the
// render scale changes (window resized, moved to another monitor, UI scale).
struct GciFontSpec { string filename; int size; };
static map<int, GciFontSpec> fontSpecs;
static float s_fontScale = 0.0f;

// Extra size multiplier for text only, on top of the UI scale (1.0 = as designed)
static float s_textScale = 1.0f;

void GciSetTextScale ( float scale )
{
    if ( scale < 0.5f ) scale = 0.5f;
    if ( scale > 3.0f ) scale = 3.0f;
    s_textScale = scale;               // fonts pick it up on their next use
}

float GciGetTextScale ()
{
    return s_textScale;
}

// Pixel density fonts are rasterised at: physical pixels per logical pixel
// times the text scale. Glyph sizes are still divided by the render scale
// alone, so the text scale makes text bigger in the layout.
static float _GciFontRasterScale ()
{
    return GciGetRenderScale() * s_textScale;
}

static TTF_Font *_GciOpenFont ( const char *filename, int size, float scale )
{
    int pointSize = int ( size * scale * 72.0 / 96.0 + 0.5 );
    if ( pointSize < 1 ) pointSize = 1;
    TTF_Font *font = TTF_OpenFont ( filename, pointSize );
    if ( !font )
        printf ( "TTF_OpenFont(%s, %d) failed: %s\n", filename, pointSize, TTF_GetError() );
    return font;
}

static void _GciRefreshFontScale ()
{
    float scale = _GciFontRasterScale();
    if ( scale == s_fontScale ) return;
    s_fontScale = scale;

    for ( auto &kv : fontSpecs ) {
        TTF_Font *font = _GciOpenFont ( kv.second.filename.c_str(), kv.second.size, scale );
        if ( !font ) continue;                 // keep the old one rather than lose text
        if ( fonts[kv.first] ) TTF_CloseFont ( fonts[kv.first] );
        fonts[kv.first] = font;
    }
}

int  gci_defaultfont = HELVETICA_12;
bool gci_truetypeenabled = false;


void GciSetDefaultFont ( int STYLE )
{
    gci_defaultfont = STYLE;
}

void GciDrawText ( int x, int y, char *text )
{
    GciDrawText ( x, y, text, gci_defaultfont );
}

int GciTextWidth ( char *text )
{
    return GciTextWidth ( text, gci_defaultfont );
}

void GciEnableTrueTypeSupport ()
{
    if ( !s_ttfInited ) {
        if ( TTF_Init() != 0 ) {
            printf ( "TTF_Init failed: %s\n", TTF_GetError() );
            return;
        }
        s_ttfInited = true;
    }
    gci_truetypeenabled = true;
}

void GciDisableTrueTypeSupport ()
{
    gci_truetypeenabled = false;
}

bool GciRegisterTrueTypeFont ( const char *filename )
{
    return true;
}

bool GciUnregisterTrueTypeFont ( const char *filename )
{
    return true;
}

void GciDrawText ( int x, int y, char *text, int STYLE )
{
    if ( !text || !text[0] ) return;

    _GciRefreshFontScale ();

    if ( !gci_truetypeenabled || !fonts[STYLE] ) {
        GciFallbackDrawText ( x, y, text, STYLE );
        return;
    }

    TTF_Font *font = fonts[STYLE];
    Gfx2dColor col = Gfx2d_GetCurrentColor();
    SDL_Color sdlCol = {
        (Uint8)( col.r * 255.0f ),
        (Uint8)( col.g * 255.0f ),
        (Uint8)( col.b * 255.0f ),
        255
    };

    SDL_Surface *surf = TTF_RenderUTF8_Blended ( font, text, sdlCol );
    if ( !surf ) {
        GciFallbackDrawText ( x, y, text, STYLE );
        return;
    }

    int tw = surf->w;
    int th = surf->h;

    SDL_Texture *tex = SDL_CreateTextureFromSurface ( g_sdlRenderer, surf );
    SDL_FreeSurface ( surf );
    if ( !tex ) {
        GciFallbackDrawText ( x, y, text, STYLE );
        return;
    }

    SDL_SetTextureBlendMode ( tex, SDL_BLENDMODE_BLEND );
    SDL_SetTextureScaleMode ( tex, SDL_ScaleModeNearest );

    // Baseline at screen (x, y); ascenders go upward (smaller y in top-down coords).
    // The font was loaded at pointSize*scale, so divide the texture dimensions back
    // to logical coords — SDL's upscale to the drawable cancels it out perfectly.
    //
    // Map the glyph texture 1:1 onto physical pixels. With an integer logical
    // rect SDL would stretch it by a fraction of a pixel and land it between
    // pixels, which makes scaled text look fuzzy. Instead, size the rect in
    // float logical units and snap its corner to a whole physical pixel.
    float scaleX, scaleY;
    SDL_RenderGetScale ( g_sdlRenderer, &scaleX, &scaleY );
    if ( scaleX <= 0.0f ) scaleX = 1.0f;
    if ( scaleY <= 0.0f ) scaleY = 1.0f;
    SDL_Rect viewport;
    SDL_RenderGetViewport ( g_sdlRenderer, &viewport );

    int ascent  = TTF_FontAscent ( font );
    float physX = floorf ( ( viewport.x + x ) * scaleX + 0.5f );
    float physY = floorf ( ( viewport.y + y ) * scaleY + 0.5f ) - ascent;

    SDL_FRect dst = {
        physX / scaleX - viewport.x,
        physY / scaleY - viewport.y,
        tw / scaleX,
        th / scaleY
    };
    SDL_RenderCopyF ( g_sdlRenderer, tex, NULL, &dst );

    SDL_DestroyTexture ( tex );

    // Restore SDL draw colour to match s_color (SDL_RenderCopy doesn't change it)
    SDL_SetRenderDrawColor ( g_sdlRenderer,
        (Uint8)(col.r * 255.0f), (Uint8)(col.g * 255.0f),
        (Uint8)(col.b * 255.0f), (Uint8)(col.a * 255.0f) );
}

int GciTextWidth ( char *text, int STYLE )
{
    if ( !text || !text[0] ) return 0;
    _GciRefreshFontScale ();
    if ( fonts[STYLE] ) {
        int w = 0, h = 0;
        TTF_SizeUTF8 ( fonts[STYLE], text, &w, &h );
        // Font was loaded at physical scale; convert back to logical coords
        return (int)( w / GciGetRenderScale() + 0.5f );
    }
    return GciFallbackTextWidth ( text, STYLE );
}

bool GciLoadTrueTypeFont ( int index, char *fontname, char *filename, int size )
{
    if ( !gci_truetypeenabled ) {
        printf ( "GciLoadTrueTypeFont called, but truetypes are not enabled\n" );
        return false;
    }

    // Render at physical pixel density so text is crisp after SDL's logical scaling.
    float scale    = _GciFontRasterScale();
    TTF_Font *font = _GciOpenFont ( filename, size, scale );
    if ( !font ) return false;

    GciDeleteTrueTypeFont ( index );
    fonts[index] = font;
    GciFontSpec spec = { filename, size };
    fontSpecs[index] = spec;
    s_fontScale = scale;
    return true;
}

void GciDeleteTrueTypeFont ( int index )
{
    if ( fonts[index] ) {
        TTF_CloseFont ( fonts[index] );
        fonts[index] = NULL;
    }
    fontSpecs.erase ( index );
}

void GciDeleteAllTrueTypeFonts ()
{
    for ( auto &kv : fonts ) {
        if ( kv.second ) {
            TTF_CloseFont ( kv.second );
            kv.second = NULL;
        }
    }
    fonts.clear();
    fontSpecs.clear();

    if ( s_ttfInited ) {
        TTF_Quit();
        s_ttfInited = false;
    }
}
