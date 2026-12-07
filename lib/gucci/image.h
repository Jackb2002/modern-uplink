// Image.h: interface for the Image class.
//
//////////////////////////////////////////////////////////////////////

#ifndef _INCLUDED_IMAGE_H
#define _INCLUDED_IMAGE_H

/*
#ifdef _DEBUG
#include "slasher.h"
#endif
*/


class Image
{

protected:

	int width, height;				// Size of the pixel data
	int drawwidth, drawheight;		// Size the image is drawn at, in logical (layout) pixels.
									// Equal to width/height for normal art; smaller for
									// high-resolution (@2x, @3x...) art so it lands in the same space.
	char alpha;
	bool hastransparency;			// Loaded with its own transparent pixels (PNG). Drawn
									// blended, and SetAlpha leaves its alpha alone.
        unsigned char *rgb_pixels;
	void *sdl_texture;			// SDL_Texture* — opaque to avoid pulling SDL.h into all includers

	void SetAlphaBorderRec ( int x, int y, unsigned char a, unsigned char r, unsigned char g, unsigned char b );
	void EnsureTexture ();
	void InvalidateTexture ();
	void DrawTexture ( int x, int y, int destw, int desth, bool blend );

public:

	unsigned char *pixels;

	Image();
	Image( const Image& img );

	virtual ~Image();

	void LoadRAW ( char *filename, int sizex, int sizey );
	void LoadTIF ( char *filename );
	void LoadPNG ( char *filename );
	void Load    ( char *filename );						// Picks the loader from the file extension (.png, else TIF)

	// Tells the image its pixels are 'scale' times the size it should be drawn at
	// (2 for @2x art). Draw sizes become pixel size / scale.
	void SetPixelScale ( int scale );
	
        unsigned char *GetRGBPixels();
	
	void  SetAlpha ( float newalpha );
	void  SetAlphaBorder ( float newalpha, float r, float g, float b );
	float GetAlpha ();

	int Width ();									// Draw size in logical pixels (use for layout)
	int Height ();
	int PixelWidth ();								// Size of the pixel data
	int PixelHeight ();
	bool IsHighRes ();
	bool HasTransparency ();								// Pixel data is larger than the draw size

	void FlipAroundH ();
	void Scale ( int newwidth, int newheight );		// Sets the draw size. Normal art is also resampled to
													// that size (as before); high-res art keeps its pixels.
	void ScaleToOpenGL ();							// Resizes to valid OGL sizes (powers of 2)

	void Draw ( int x, int y );
	void Draw ( int x, int y, int destw, int desth );	// scaled
	void DrawBlend ( int x, int y );

	void CreateErrorBitmap ();						// Makes the image into an error cross

	// x, y are in draw (logical) coordinates
	char GetPixelR ( int x, int y );
	char GetPixelG ( int x, int y );
	char GetPixelB ( int x, int y );

};

#endif
