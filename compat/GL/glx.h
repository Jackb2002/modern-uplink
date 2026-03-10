/* macOS OpenGL compatibility shim — GLX is not available on macOS */
#ifndef __APPLE__
#include_next <GL/glx.h>
#endif
