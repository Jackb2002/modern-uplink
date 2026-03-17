
/*
    Gfx2d — SDL_Renderer backend  (Phase 4)

    All calls map to SDL_Renderer equivalents.
    No OpenGL code remains in this file.
    Every call site that uses the Gfx2d_* API is unchanged.
*/

#include <SDL2/SDL.h>
#include <vector>

#include "gfx2d.h"

extern SDL_Renderer *g_sdlRenderer;


// ============================================================================
// Stored screen dimensions (updated by Gfx2d_SetScreenSize)

static int s_screenW = 640;
static int s_screenH = 480;


// ============================================================================
// Lifecycle

void Gfx2d_SetScreenSize ( int w, int h )
{
    s_screenW = w;
    s_screenH = h;
}


// ============================================================================
// State

static Gfx2dColor s_color = { 1.0f, 1.0f, 1.0f, 1.0f };

void Gfx2d_SetColor ( float r, float g, float b, float a )
{
    s_color = { r, g, b, a };
    SDL_SetRenderDrawColor ( g_sdlRenderer,
        (Uint8)(r * 255.0f), (Uint8)(g * 255.0f),
        (Uint8)(b * 255.0f), (Uint8)(a * 255.0f) );
}

Gfx2dColor Gfx2d_GetCurrentColor ()
{
    return s_color;
}

void Gfx2d_SetLineWidth ( float w )
{
    // SDL_Renderer has no line-width concept — no-op.
    (void)w;
}


// ============================================================================
// Filled primitives

void Gfx2d_FillRect ( int x, int y, int w, int h )
{
    SDL_Rect r = { x, y, w, h };
    SDL_RenderFillRect ( g_sdlRenderer, &r );
}

void Gfx2d_FillGradientRect ( int x, int y, int w, int h,
                               Gfx2dColor tl, Gfx2dColor tr,
                               Gfx2dColor br, Gfx2dColor bl )
{
    // Two triangles covering the quad (TL, TR, BR, BL).
    // Winding matches the original GL_QUADS BL→TL→TR→BR order.
    SDL_Vertex verts[4] = {
        { { (float)x,       (float)y       }, { (Uint8)(tl.r*255),(Uint8)(tl.g*255),(Uint8)(tl.b*255),(Uint8)(tl.a*255) }, {0,0} },
        { { (float)(x + w), (float)y       }, { (Uint8)(tr.r*255),(Uint8)(tr.g*255),(Uint8)(tr.b*255),(Uint8)(tr.a*255) }, {0,0} },
        { { (float)(x + w), (float)(y + h) }, { (Uint8)(br.r*255),(Uint8)(br.g*255),(Uint8)(br.b*255),(Uint8)(br.a*255) }, {0,0} },
        { { (float)x,       (float)(y + h) }, { (Uint8)(bl.r*255),(Uint8)(bl.g*255),(Uint8)(bl.b*255),(Uint8)(bl.a*255) }, {0,0} },
    };
    int indices[6] = { 0, 1, 2, 0, 2, 3 };
    SDL_RenderGeometry ( g_sdlRenderer, NULL, verts, 4, indices, 6 );
}


// ============================================================================
// Outlined primitives

void Gfx2d_DrawRect ( int x, int y, int w, int h )
{
    SDL_Rect r = { x, y, w - 1, h - 1 };
    SDL_RenderDrawRect ( g_sdlRenderer, &r );
}

void Gfx2d_DrawLine ( int x1, int y1, int x2, int y2 )
{
    SDL_RenderDrawLine ( g_sdlRenderer, x1, y1, x2, y2 );
}


// ============================================================================
// Convenience colour helpers

void Gfx2d_SetColorUB ( unsigned char r, unsigned char g, unsigned char b )
{
    s_color = { r / 255.0f, g / 255.0f, b / 255.0f, 1.0f };
    SDL_SetRenderDrawColor ( g_sdlRenderer, r, g, b, 255 );
}


// ============================================================================
// Triangle

void Gfx2d_FillTriangle ( int x1, int y1, int x2, int y2, int x3, int y3 )
{
    SDL_Color col = {
        (Uint8)(s_color.r * 255), (Uint8)(s_color.g * 255),
        (Uint8)(s_color.b * 255), (Uint8)(s_color.a * 255)
    };
    SDL_Vertex verts[3] = {
        { { (float)x1, (float)y1 }, col, {0,0} },
        { { (float)x2, (float)y2 }, col, {0,0} },
        { { (float)x3, (float)y3 }, col, {0,0} },
    };
    SDL_RenderGeometry ( g_sdlRenderer, NULL, verts, 3, NULL, 0 );
}

// Float-coordinate rect

void Gfx2d_FillRectF ( float x, float y, float w, float h )
{
    SDL_FRect r = { x, y, w, h };
    SDL_RenderFillRectF ( g_sdlRenderer, &r );
}


// ============================================================================
// Line stipple — no-op in SDL_Renderer (renders solid lines; acceptable)

void Gfx2d_EnableLineStipple ( int factor, unsigned short pattern )
{
    (void)factor; (void)pattern;
}

void Gfx2d_DisableLineStipple ()
{
}


// ============================================================================
// Polylines

static std::vector<SDL_Point> s_polyPoints;

void Gfx2d_BeginPolyLine ()
{
    s_polyPoints.clear();
}

void Gfx2d_PolyVertex ( int x, int y )
{
    SDL_Point p = { x, y };
    s_polyPoints.push_back ( p );
}

void Gfx2d_EndPolyLine ()
{
    if ( s_polyPoints.size() >= 2 )
        SDL_RenderDrawLines ( g_sdlRenderer, s_polyPoints.data(), (int)s_polyPoints.size() );
    s_polyPoints.clear();
}


// ============================================================================
// Clipping

void Gfx2d_SetClipRect ( int x, int y, int w, int h )
{
    // SDL_Renderer uses Y=0 at top — no Y-flip needed (unlike the GL version).
    SDL_Rect clip = { x, y, w, h };
    SDL_RenderSetClipRect ( g_sdlRenderer, &clip );
}

void Gfx2d_ClearClipRect ()
{
    SDL_RenderSetClipRect ( g_sdlRenderer, NULL );
}
