/* Windows compatibility shim: SDL2 dev packages on Windows put headers
   directly in include/, not include/SDL2/. This redirects <SDL2/SDL.h>
   to the real header for code written with Linux/macOS include style. */
#pragma once
#include "../SDL.h"
