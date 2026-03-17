
/*
    Gfx2d — 2D drawing abstraction layer
    =====================================
    Thin wrappers over the 2D primitives used throughout the game.
    Currently backed by OpenGL fixed-function (Phase 0).
    In Phase 4, the implementations in gfx2d.cpp swap to SDL_Renderer
    with no changes to any call site.

    Coordinate system: x=0 left, y=0 top  (matches Eclipse / game UI).
    Colour components: 0.0 – 1.0.
*/

#ifndef _included_gfx2d_h
#define _included_gfx2d_h


// ============================================================================
// Types

struct Gfx2dColor {
    float r, g, b, a;
};


// ============================================================================
// Lifecycle

// Call once at startup and again if the window is resized.
// Gfx2d uses the stored height to flip the Y-axis for glScissor
// (GL framebuffer has Y=0 at the bottom; the game has Y=0 at the top).
// In Phase 4 this flip disappears and SDL_RenderSetLogicalSize is used instead.
void Gfx2d_SetScreenSize ( int w, int h );


// ============================================================================
// State

// Set the current draw colour.  Consumed by Gfx2d_FillRect / Gfx2d_DrawRect /
// Gfx2d_DrawLine.  Maps to glColor4f in Phase 0; SDL_SetRenderDrawColor in Phase 4.
void Gfx2d_SetColor ( float r, float g, float b, float a = 1.0f );

// Return the last colour set via Gfx2d_SetColor.  Used by GciDrawText (Phase 2)
// to tint SDL_ttf glyphs with the current draw colour.
Gfx2dColor Gfx2d_GetCurrentColor ();

// Set the line width for subsequent DrawRect / DrawLine calls.
// Maps to glLineWidth in Phase 0; SDL_Renderer has no direct equivalent —
// in Phase 4 this becomes a stored hint used by the geometry renderer.
void Gfx2d_SetLineWidth ( float w );


// ============================================================================
// Filled primitives  (use current colour)

// Solid filled rectangle.
void Gfx2d_FillRect ( int x, int y, int w, int h );

// Rectangle with per-corner colours (diagonal/vertical gradient effects).
// Corner order matches game's screen coordinates (y=0 at top):
//   tl = top-left,  tr = top-right,  br = bottom-right,  bl = bottom-left
void Gfx2d_FillGradientRect ( int x, int y, int w, int h,
                               Gfx2dColor tl, Gfx2dColor tr,
                               Gfx2dColor br, Gfx2dColor bl );


// ============================================================================
// Outlined primitives  (use current colour)

// Hollow rectangle outline (1px by default, respects Gfx2d_SetLineWidth).
void Gfx2d_DrawRect ( int x, int y, int w, int h );

// Single straight line segment.
void Gfx2d_DrawLine ( int x1, int y1, int x2, int y2 );


// ============================================================================
// Convenience colour helpers

// Set colour from unsigned-byte components (0-255), matching glColor3ub.
void Gfx2d_SetColorUB ( unsigned char r, unsigned char g, unsigned char b );


// ============================================================================
// Triangle  (replacement for GL_TRIANGLES with a single triangle)
void Gfx2d_FillTriangle ( int x1, int y1, int x2, int y2, int x3, int y3 );

// Float-coordinate rect  (replacement for GL_QUADS with glVertex2f)
void Gfx2d_FillRectF ( float x, float y, float w, float h );


// ============================================================================
// Line stipple  (dashed lines — GL_LINE_STIPPLE)
// Phase 0: thin wrapper over glLineStipple + glEnable/glDisable.
// Phase 4: becomes a no-op (SDL_Renderer renders solid lines; acceptable).
void Gfx2d_EnableLineStipple  ( int factor, unsigned short pattern );
void Gfx2d_DisableLineStipple ();


// ============================================================================
// Polylines  (replacement for GL_LINE_STRIP and multi-segment GL_LINES)
//
// Usage:
//   Gfx2d_SetColor(...);
//   Gfx2d_SetLineWidth(...);
//   Gfx2d_BeginPolyLine();
//     Gfx2d_PolyVertex(x0, y0);
//     Gfx2d_PolyVertex(x1, y1);
//     ...
//   Gfx2d_EndPolyLine();
//
// In Phase 0 this maps directly to glBegin(GL_LINE_STRIP) / glVertex2i / glEnd.
// In Phase 4 it maps to SDL_RenderGeometry line strips.
void Gfx2d_BeginPolyLine ();
void Gfx2d_PolyVertex    ( int x, int y );
void Gfx2d_EndPolyLine   ();


// ============================================================================
// Clipping

// Restrict subsequent drawing to the given rectangle.
void Gfx2d_SetClipRect ( int x, int y, int w, int h );

// Remove the clip rectangle — drawing is unrestricted again.
void Gfx2d_ClearClipRect ();


#endif // _included_gfx2d_h
