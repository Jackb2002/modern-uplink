/* macOS OpenGL compatibility shim */
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include_next <GL/glut.h>
#endif
