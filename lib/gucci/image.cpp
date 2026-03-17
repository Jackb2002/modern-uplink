// Image.cpp: implementation of the Image class.
//
//////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WIN32
#include <windows.h>
#endif

#include <SDL2/SDL.h>

#include "tiff.h"
#include "tiffio.h"

#include "image.h"

#include "mmgr.h"

extern SDL_Renderer *g_sdlRenderer;


//////////////////////////////////////////////////////////////////////
// Texture helpers
//////////////////////////////////////////////////////////////////////

void Image::InvalidateTexture ()
{
	if ( sdl_texture ) {
		SDL_DestroyTexture ( (SDL_Texture *)sdl_texture );
		sdl_texture = NULL;
	}
}

void Image::EnsureTexture ()
{
	if ( sdl_texture ) return;
	if ( !pixels || !g_sdlRenderer ) return;

	// pixels[] is stored bottom-to-top (OpenGL convention).
	// SDL_Renderer expects top-to-bottom, so flip rows.
	unsigned char *flipped = new unsigned char [ width * height * 4 ];
	for ( int y = 0; y < height; ++y )
		memcpy ( flipped + y * width * 4,
		         pixels  + (height - 1 - y) * width * 4,
		         width * 4 );

	// Byte order in pixels[]: R, G, B, A  →  masks for little-endian:
	SDL_Surface *surf = SDL_CreateRGBSurfaceFrom (
		flipped, width, height, 32, width * 4,
		0x000000FF,   // R mask
		0x0000FF00,   // G mask
		0x00FF0000,   // B mask
		0xFF000000    // A mask
	);

	if ( surf ) {
		sdl_texture = SDL_CreateTextureFromSurface ( g_sdlRenderer, surf );
		SDL_FreeSurface ( surf );
	}

	delete [] flipped;
}


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

Image::Image()
{
	pixels = NULL;
	rgb_pixels = NULL;
	sdl_texture = NULL;
}

Image::Image( const Image& img )
{
	width = img.width;
	height = img.height;
	alpha = img.alpha;
	sdl_texture = NULL;  // never copy SDL texture handles

	pixels = NULL;
	if ( img.pixels ) {
		pixels = new unsigned char [ width * height * 4 ];
		memcpy ( pixels, img.pixels, width * height * 4 );
	}

	rgb_pixels = NULL;
	if ( img.rgb_pixels ) {
	    rgb_pixels = new unsigned char [ width * height * 3 ];
		memcpy ( rgb_pixels, img.rgb_pixels, width * height * 3 );
	}
}

Image::~Image()
{
	InvalidateTexture ();
	if ( pixels )
		delete [] pixels;
	if ( rgb_pixels )
		delete [] rgb_pixels;
}

void Image::LoadRAW ( char *filename, int sizex, int sizey )
{
	width = sizex;
	height = sizey;

	if ( rgb_pixels ) {
		delete [] rgb_pixels;
		rgb_pixels = NULL;
	}

	InvalidateTexture ();

	if ( pixels )
		delete [] pixels;
	pixels = new unsigned char [sizex * sizey * 4];

	FILE *file = fopen ( filename, "rb" );

	if ( !file ) {
		printf ( "GUCCI Error - failed to load RAW image %s\n", filename );
		CreateErrorBitmap ();
		return;
	}

	for ( int y = 0; y < sizey; ++y ) {
		for ( int x = 0; x < sizex; ++x ) {

			for ( int i = 0; i < 3; ++i ) {

				int thechar = fgetc ( file );
				pixels [((height-y-1) * width + x) * 4 + i] = (unsigned char) thechar;

			}

			pixels [((height-y-1) * width + x) * 4 + 3] = alpha;

		}
	}

	fclose ( file );
}

void Image::LoadTIF ( char *filename )
{
    char emsg[1024];
	TIFFRGBAImage img;

    TIFF *tif = TIFFOpen(filename, "r");
    if ( !tif ) {
        printf ( "GUCCI Error - failed to load TIF %s\n", filename );
		CreateErrorBitmap ();
		return;
	}

    TIFFRGBAImageBegin (&img, tif, 0, emsg);
    int npixels = img.width * img.height;
	uint32 *raster = new uint32 [npixels * sizeof(uint32)];

	TIFFRGBAImageGet(&img, raster, img.width, img.height);

	width = img.width;
	height = img.height;

	if ( rgb_pixels ) {
		delete [] rgb_pixels;
		rgb_pixels = NULL;
	}

	InvalidateTexture ();

	if ( pixels )
		delete [] pixels;
	pixels = (unsigned char *) raster;

    TIFFRGBAImageEnd(&img);
	TIFFClose ( tif );
}

void Image::SetAlpha ( float newalpha )
{
	alpha = (unsigned char) ( newalpha * 256.0 );
	unsigned char a = (unsigned char) ( newalpha * 255.0 );

	if ( pixels ) {
		for ( int x = 0; x < width; ++x )
			for ( int y = 0; y < height; ++y )
				pixels [( y * width + x) * 4 + 3] = a;
		InvalidateTexture ();
	}
}

void Image::SetAlphaBorderRec ( int x, int y, unsigned char a, unsigned char r, unsigned char g, unsigned char b )
{
	if ( 0 <= x && x < width && 0 <= y && y < height ) {
		unsigned char *curpixel = &pixels [( y * width + x) * 4];
		if ( curpixel[3] != a && curpixel[0] == r && curpixel[1] == g && curpixel[2] == b ) {
			curpixel[3] = a;
			SetAlphaBorderRec ( x - 1, y, a, r, g, b );
			SetAlphaBorderRec ( x + 1, y, a, r, g, b );
			SetAlphaBorderRec ( x, y - 1, a, r, g, b );
			SetAlphaBorderRec ( x, y + 1, a, r, g, b );
		}
	}
}

void Image::SetAlphaBorder ( float newalpha, float testred, float testgreen, float testblue )
{
	unsigned char a = (unsigned char) ( newalpha * 255.0 );
	unsigned char r = (unsigned char) ( testred * 255.0 );
	unsigned char g = (unsigned char) ( testgreen * 255.0 );
	unsigned char b = (unsigned char) ( testblue * 255.0 );

	if ( pixels ) {
		for ( int x = 0; x < width; ++x ) {
			SetAlphaBorderRec ( x, 0, a, r, g, b );
			SetAlphaBorderRec ( x, height - 1, a, r, g, b );
		}

		for ( int y = 0; y < height; ++y ) {
			SetAlphaBorderRec ( 0, y, a, r, g, b );
			SetAlphaBorderRec ( width - 1, y, a, r, g, b );
		}

		InvalidateTexture ();
	}
}

float Image::GetAlpha ()
{
	return float ( alpha / 256.0 );
}

int Image::Width ()
{
	return width;
}

int Image::Height ()
{
	return height;
}

void Image::FlipAroundH ()
{
	if ( pixels ) {
		unsigned char *newpixels = new unsigned char [width * height * 4];

		for ( int y = 0; y < height; ++y ) {
			unsigned char *source = pixels + y * width * 4;
			unsigned char *dest = newpixels + (width * (height-1) * 4) - (y * width * 4);
			memcpy ( (void *) dest, (void *) source, width * 4 );
		}

		if ( rgb_pixels ) {
			delete [] rgb_pixels;
			rgb_pixels = NULL;
		}

		InvalidateTexture ();
		delete [] pixels;
		pixels = newpixels;
	}
}

void Image::Scale ( int newwidth, int newheight )
{
	if ( pixels ) {
		unsigned char *newpixels = new unsigned char [newwidth * newheight * 4];

		for ( int x = 0; x < newwidth; ++x ) {
			for ( int y = 0; y < newheight; ++y ) {

				int scaleX = (int)( ((float) x / (float) newwidth)  * width  );
				int scaleY = (int)( ((float) y / (float) newheight) * height );

				for ( int i = 0; i < 4; ++i )
					newpixels [ (y * newwidth + x) * 4 + i ] = pixels [ (scaleY * width + scaleX) * 4 + i ];
			}
		}

		if ( rgb_pixels ) {
			delete [] rgb_pixels;
			rgb_pixels = NULL;
		}

		InvalidateTexture ();
		delete [] pixels;
		pixels = newpixels;

		width = newwidth;
		height = newheight;
	}
}

void Image::ScaleToOpenGL ()
{
	// SDL_Renderer supports arbitrary texture sizes — no power-of-2 requirement.
	// This is now a no-op.
}

void Image::Draw ( int x, int y )
{
	if ( pixels ) {
		EnsureTexture ();
		if ( !sdl_texture ) return;
		SDL_Rect dst = { x, y, width, height };
		SDL_SetTextureBlendMode ( (SDL_Texture *)sdl_texture, SDL_BLENDMODE_NONE );
		SDL_RenderCopy ( g_sdlRenderer, (SDL_Texture *)sdl_texture, NULL, &dst );
	}
}

void Image::Draw ( int x, int y, int destw, int desth )
{
	if ( pixels ) {
		EnsureTexture ();
		if ( !sdl_texture ) return;
		SDL_Rect dst = { x, y, destw, desth };
		SDL_SetTextureBlendMode ( (SDL_Texture *)sdl_texture, SDL_BLENDMODE_NONE );
		SDL_RenderCopy ( g_sdlRenderer, (SDL_Texture *)sdl_texture, NULL, &dst );
	}
}

unsigned char *Image::GetRGBPixels()
{
	if ( pixels ) {
		if ( rgb_pixels == NULL ) {
			rgb_pixels = new unsigned char [ width * height * 3 ];

			for ( int x = 0; x < width; ++x )
				for ( int y = 0; y < height; ++y )
					for ( int i = 0; i < 3; ++i)
						rgb_pixels[3 * (y * width + x) + i] = pixels[4 * (y * width + x) + i];
		}
	}

	return rgb_pixels;
}

void Image::DrawBlend ( int x, int y )
{
	if ( pixels ) {
		EnsureTexture ();
		if ( !sdl_texture ) return;
		SDL_Rect dst = { x, y, width, height };
		SDL_SetTextureBlendMode ( (SDL_Texture *)sdl_texture, SDL_BLENDMODE_BLEND );
		SDL_RenderCopy ( g_sdlRenderer, (SDL_Texture *)sdl_texture, NULL, &dst );
	}
}

void Image::CreateErrorBitmap ()
{
	width = 32;
	height = 32;
	uint32 *newimage = new uint32 [ width * height * sizeof(uint32) ];

	uint32 WHITE = 0xFFFFFFFF;
	uint32 BLACK = 0xFF000000;

	for ( int x = 0; x < width; ++x ) {
		for ( int y = 0; y < height; ++y ) {

			if ( x == 0 || y == 0 || x == width - 1 || y == height - 1 || x == y || x + y == width )
				newimage [y * width + x] = WHITE;

			else
				newimage [y * width + x] = BLACK;

		}
	}

	if ( rgb_pixels ) {
		delete [] rgb_pixels;
		rgb_pixels = NULL;
	}

	InvalidateTexture ();
	if ( pixels )
		delete [] pixels;
	pixels = (unsigned char *) newimage;
}

char Image::GetPixelR ( int x, int y )
{
	if ( pixels ) {
		if ( x < 0 || x >= width ||
	  		 y < 0 || y >= height )
			 return -1;
		else
			return ( pixels [(y * width + x) * 4] );
	}
	 return -1;
}

char Image::GetPixelG ( int x, int y )
{
	if ( pixels ) {
		if ( x < 0 || x >= width ||
	  		 y < 0 || y >= height )
			 return -1;
		else
			return ( pixels [(y * width + x) * 4 + 1] );
	}
	 return -1;
}

char Image::GetPixelB ( int x, int y )
{
	if ( pixels ) {
		if ( x < 0 || x >= width ||
	  		 y < 0 || y >= height )
			return -1;
		else
			return ( pixels [(y * width + x) * 4 + 2] );
	}
	 return -1;
}
