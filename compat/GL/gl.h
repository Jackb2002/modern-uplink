/* macOS OpenGL compatibility shim */
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include_next <GL/gl.h>
#endif
