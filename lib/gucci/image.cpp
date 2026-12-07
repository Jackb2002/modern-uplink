// Image.cpp: implementation of the Image class.
//
//////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>

#ifdef WIN32
#include <windows.h>
#endif

#include <SDL2/SDL.h>

#include "tiff.h"
#include "tiffio.h"

// PNG loading. stb_image is a single public-domain header; the implementation
// is compiled here, before mmgr.h, so its malloc/free are the plain ones.
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#include "stb_image.h"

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

	// Classic art keeps hard pixel edges. High-res art is usually drawn smaller
	// than its pixel size, so filter it smoothly.
	if ( sdl_texture )
		SDL_SetTextureScaleMode ( (SDL_Texture *)sdl_texture,
		                          IsHighRes () ? SDL_ScaleModeLinear : SDL_ScaleModeNearest );

	delete [] flipped;
}

// Turns a logical rectangle into one whose edges sit on whole physical pixels,
// the same way GciDrawText places text. Without this, at UI scales like 125%
// an image would start part-way into a pixel and look smeared, and images
// placed side by side could show a seam between them.
static SDL_FRect SnapToPhysicalPixels ( int x, int y, int w, int h )
{
	float scaleX, scaleY;
	SDL_RenderGetScale ( g_sdlRenderer, &scaleX, &scaleY );
	if ( scaleX <= 0.0f ) scaleX = 1.0f;
	if ( scaleY <= 0.0f ) scaleY = 1.0f;
	SDL_Rect viewport;
	SDL_RenderGetViewport ( g_sdlRenderer, &viewport );

	float left   = floorf ( ( viewport.x + x     ) * scaleX + 0.5f );
	float top    = floorf ( ( viewport.y + y     ) * scaleY + 0.5f );
	float right  = floorf ( ( viewport.x + x + w ) * scaleX + 0.5f );
	float bottom = floorf ( ( viewport.y + y + h ) * scaleY + 0.5f );

	SDL_FRect dst = {
		left / scaleX - viewport.x,
		top  / scaleY - viewport.y,
		( right - left ) / scaleX,
		( bottom - top ) / scaleY
	};
	return dst;
}

void Image::DrawTexture ( int x, int y, int destw, int desth, bool blend )
{
	if ( !pixels ) return;
	EnsureTexture ();
	if ( !sdl_texture ) return;
	SDL_FRect dst = SnapToPhysicalPixels ( x, y, destw, desth );
	SDL_SetTextureBlendMode ( (SDL_Texture *)sdl_texture,
	                          ( blend || hastransparency ) ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE );
	SDL_RenderCopyF ( g_sdlRenderer, (SDL_Texture *)sdl_texture, NULL, &dst );
}


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

Image::Image()
{
	width = height = 0;
	drawwidth = drawheight = 0;
	alpha = 0;
	hastransparency = false;
	pixels = NULL;
	rgb_pixels = NULL;
	sdl_texture = NULL;
}

Image::Image( const Image& img )
{
	width = img.width;
	height = img.height;
	drawwidth = img.drawwidth;
	drawheight = img.drawheight;
	alpha = img.alpha;
	hastransparency = img.hastransparency;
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
	drawwidth = sizex;
	drawheight = sizey;
	hastransparency = false;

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
	drawwidth = width;
	drawheight = height;
	hastransparency = false;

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

void Image::LoadPNG ( char *filename )
{
	if ( !filename ) {
		printf ( "GUCCI Error - failed to load PNG (no file)\n" );
		CreateErrorBitmap ();
		return;
	}

	int w = 0, h = 0, channels = 0;
	unsigned char *data = stbi_load ( filename, &w, &h, &channels, 4 );
	if ( !data ) {
		printf ( "GUCCI Error - failed to load PNG %s : %s\n", filename, stbi_failure_reason () );
		CreateErrorBitmap ();
		return;
	}

	if ( rgb_pixels ) {
		delete [] rgb_pixels;
		rgb_pixels = NULL;
	}

	InvalidateTexture ();

	if ( pixels )
		delete [] pixels;
	pixels = new unsigned char [ w * h * 4 ];

	// PNG rows run top to bottom; Image keeps them bottom to top like the TIF loader.
	for ( int y = 0; y < h; ++y )
		memcpy ( pixels + ( h - 1 - y ) * w * 4, data + y * w * 4, w * 4 );

	stbi_image_free ( data );

	hastransparency = false;
	for ( int i = 0; i < w * h; ++i )
		if ( pixels [i * 4 + 3] != 255 ) { hastransparency = true; break; }

	width = w;
	height = h;
	drawwidth = w;
	drawheight = h;
}

void Image::Load ( char *filename )
{
	if ( !filename ) {
		printf ( "GUCCI Error - failed to load image (no file)\n" );
		CreateErrorBitmap ();
		return;
	}

	const char *ext = strrchr ( filename, '.' );
	if ( ext && ( ext[1] == 'p' || ext[1] == 'P' ) &&
	            ( ext[2] == 'n' || ext[2] == 'N' ) &&
	            ( ext[3] == 'g' || ext[3] == 'G' ) && ext[4] == '\0' )
		LoadPNG ( filename );
	else
		LoadTIF ( filename );
}

void Image::SetPixelScale ( int scale )
{
	if ( scale < 1 ) scale = 1;
	drawwidth  = width  / scale;
	drawheight = height / scale;
	if ( drawwidth  < 1 ) drawwidth  = 1;
	if ( drawheight < 1 ) drawheight = 1;
	InvalidateTexture ();			// filtering depends on IsHighRes
}

void Image::SetAlpha ( float newalpha )
{
	alpha = (unsigned char) ( newalpha * 256.0 );
	unsigned char a = (unsigned char) ( newalpha * 255.0 );

	// Opaque art is drawn without blending, so this alpha never shows on it.
	// Art with its own transparency is drawn blended: keep its alpha as drawn
	// so it looks the same as opaque art would.
	if ( hastransparency ) return;

	if ( pixels ) {
		for ( int x = 0; x < width; ++x )
			for ( int y = 0; y < height; ++y )
				pixels [( y * width + x) * 4 + 3] = a;
		InvalidateTexture ();
	}
}

void Image::SetAlphaBorderRec ( int startx, int starty, unsigned char a, unsigned char r, unsigned char g, unsigned char b )
{
	// Flood fill from (startx, starty) over pixels of colour r,g,b, setting
	// their alpha. Uses its own stack rather than recursion so that large
	// (high-res) images can't overflow the call stack.

	std::vector<int> stack;
	stack.push_back ( startx );
	stack.push_back ( starty );

	while ( !stack.empty () ) {
		int y = stack.back (); stack.pop_back ();
		int x = stack.back (); stack.pop_back ();

		if ( x < 0 || x >= width || y < 0 || y >= height ) continue;

		unsigned char *curpixel = &pixels [( y * width + x) * 4];
		if ( curpixel[3] != a && curpixel[0] == r && curpixel[1] == g && curpixel[2] == b ) {
			curpixel[3] = a;
			stack.push_back ( x - 1 ); stack.push_back ( y );
			stack.push_back ( x + 1 ); stack.push_back ( y );
			stack.push_back ( x ); stack.push_back ( y - 1 );
			stack.push_back ( x ); stack.push_back ( y + 1 );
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
	return drawwidth;
}

int Image::Height ()
{
	return drawheight;
}

int Image::PixelWidth ()
{
	return width;
}

int Image::PixelHeight ()
{
	return height;
}

bool Image::HasTransparency ()
{
	return hastransparency;
}

bool Image::IsHighRes ()
{
	return width > drawwidth || height > drawheight;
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
	if ( pixels && IsHighRes () ) {
		// Keep the extra detail: just change the size it's drawn at and let
		// the GPU filter it.
		drawwidth  = newwidth;
		drawheight = newheight;
		return;
	}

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
		drawwidth = newwidth;
		drawheight = newheight;
	}
}

void Image::ScaleToOpenGL ()
{
	// SDL_Renderer supports arbitrary texture sizes — no power-of-2 requirement.
	// This is now a no-op.
}

void Image::Draw ( int x, int y )
{
	DrawTexture ( x, y, drawwidth, drawheight, false );
}

void Image::Draw ( int x, int y, int destw, int desth )
{
	DrawTexture ( x, y, destw, desth, false );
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
	DrawTexture ( x, y, drawwidth, drawheight, true );
}

void Image::CreateErrorBitmap ()
{
	width = 32;
	height = 32;
	drawwidth = 32;
	drawheight = 32;
	hastransparency = false;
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
		if ( drawwidth > 0 && drawheight > 0 && IsHighRes () ) {
			x = x * width  / drawwidth;
			y = y * height / drawheight;
		}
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
		if ( drawwidth > 0 && drawheight > 0 && IsHighRes () ) {
			x = x * width  / drawwidth;
			y = y * height / drawheight;
		}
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
		if ( drawwidth > 0 && drawheight > 0 && IsHighRes () ) {
			x = x * width  / drawwidth;
			y = y * height / drawheight;
		}
		if ( x < 0 || x >= width ||
	  		 y < 0 || y >= height )
			return -1;
		else
			return ( pixels [(y * width + x) * 4 + 2] );
	}
	 return -1;
}
