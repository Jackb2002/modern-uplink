/* macOS OpenGL compatibility shim */
#ifdef __APPLE__
#include <OpenGL/glu.h>
#else
#include_next <GL/glu.h>
#endif
