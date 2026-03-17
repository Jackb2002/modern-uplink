#if !defined __GUCCI_INTERNAL_H
#define __GUCCI_INTERNAL_H

void GciFallbackDrawText ( int x, int y, char *text, int STYLE );
int GciFallbackTextWidth ( char *text, int STYLE );

// Scale factor between logical (game) coordinates and physical drawable pixels.
// Set once after SDL_RenderSetLogicalSize; used by gucci.cpp for font sizing.
float GciGetRenderScale ();

#endif
