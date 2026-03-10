/* Windows compatibility shim: SDL2_mixer dev packages on Windows put headers
   directly in include/, not include/SDL2/. This redirects <SDL2/SDL_mixer.h>
   to the real header for code written with Linux/macOS include style. */
#pragma once
#include "../SDL_mixer.h"
