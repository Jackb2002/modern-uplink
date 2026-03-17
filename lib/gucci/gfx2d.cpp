
/*
    Gfx2d — OpenGL fixed-function backend  (Phase 0 / Phase 1)

    All calls map 1-to-1 to the GL calls already scattered across the
    codebase.  No behaviour change — this file is the consolidation point.

    Phase 4 replaces this file with an SDL_Renderer backend.
    Every call site that uses the Gfx2d_* API survives unchanged.
*/

#include <GL/gl.h>

#include "gfx2d.h"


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

void Gfx2d_SetColor ( float r, float g, float b, float a )
{
    glColor4f ( r, g, b, a );
}

void Gfx2d_SetLineWidth ( float w )
{
    glLineWidth ( w );
}


// ============================================================================
// Filled primitives

void Gfx2d_FillRect ( int x, int y, int w, int h )
{
    glBegin ( GL_QUADS );
        glVertex2i ( x,     y     );
        glVertex2i ( x + w, y     );
        glVertex2i ( x + w, y + h );
        glVertex2i ( x,     y + h );
    glEnd ();
}

void Gfx2d_FillGradientRect ( int x, int y, int w, int h,
                               Gfx2dColor tl, Gfx2dColor tr,
                               Gfx2dColor br, Gfx2dColor bl )
{
    // Vertex winding: BL → TL → TR → BR  (matches original button_draw /
    // panel_draw GL_QUADS order so the gradient direction is identical).
    glBegin ( GL_QUADS );
        glColor4f ( bl.r, bl.g, bl.b, bl.a );  glVertex2i ( x,     y + h );
        glColor4f ( tl.r, tl.g, tl.b, tl.a );  glVertex2i ( x,     y     );
        glColor4f ( tr.r, tr.g, tr.b, tr.a );  glVertex2i ( x + w, y     );
        glColor4f ( br.r, br.g, br.b, br.a );  glVertex2i ( x + w, y + h );
    glEnd ();
}


// ============================================================================
// Outlined primitives

void Gfx2d_DrawRect ( int x, int y, int w, int h )
{
    glBegin ( GL_LINE_LOOP );
        glVertex2i ( x,         y         );
        glVertex2i ( x + w - 1, y         );
        glVertex2i ( x + w - 1, y + h - 1 );
        glVertex2i ( x,         y + h - 1 );
    glEnd ();
}

void Gfx2d_DrawLine ( int x1, int y1, int x2, int y2 )
{
    glBegin ( GL_LINES );
        glVertex2i ( x1, y1 );
        glVertex2i ( x2, y2 );
    glEnd ();
}


// ============================================================================
// Convenience colour helpers

void Gfx2d_SetColorUB ( unsigned char r, unsigned char g, unsigned char b )
{
    glColor3ub ( r, g, b );
}


// ============================================================================
// Triangle

void Gfx2d_FillTriangle ( int x1, int y1, int x2, int y2, int x3, int y3 )
{
    glBegin ( GL_TRIANGLES );
        glVertex2i ( x1, y1 );
        glVertex2i ( x2, y2 );
        glVertex2i ( x3, y3 );
    glEnd ();
}

// Float-coordinate rect

void Gfx2d_FillRectF ( float x, float y, float w, float h )
{
    glBegin ( GL_QUADS );
        glVertex2f ( x,     y     );
        glVertex2f ( x + w, y     );
        glVertex2f ( x + w, y + h );
        glVertex2f ( x,     y + h );
    glEnd ();
}


// ============================================================================
// Line stipple

void Gfx2d_EnableLineStipple ( int factor, unsigned short pattern )
{
    glLineStipple ( factor, pattern );
    glEnable ( GL_LINE_STIPPLE );
}

void Gfx2d_DisableLineStipple ()
{
    glDisable ( GL_LINE_STIPPLE );
}


// ============================================================================
// Polylines

void Gfx2d_BeginPolyLine ()
{
    glBegin ( GL_LINE_STRIP );
}

void Gfx2d_PolyVertex ( int x, int y )
{
    glVertex2i ( x, y );
}

void Gfx2d_EndPolyLine ()
{
    glEnd ();
}


// ============================================================================
// Clipping

void Gfx2d_SetClipRect ( int x, int y, int w, int h )
{
    // glScissor uses framebuffer coordinates: Y=0 at the bottom.
    // The game uses Y=0 at the top, so we flip here.
    // Phase 4 (SDL_Renderer): SDL uses Y=0 at top — remove this flip.
    glScissor ( x, s_screenH - ( y + h ), w, h );
    glEnable  ( GL_SCISSOR_TEST );
}

void Gfx2d_ClearClipRect ()
{
    glDisable ( GL_SCISSOR_TEST );
}
