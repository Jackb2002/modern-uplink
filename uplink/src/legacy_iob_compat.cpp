// Compatibility shim for pre-VS2015 static libraries.
// __iob_func was removed from the CRT in VS2015 when the Universal CRT was introduced.
// Old .lib files (e.g. libtiff built with VS2003/2005) reference it as an exported symbol.
#include <stdio.h>

extern "C" FILE * __cdecl __iob_func(void)
{
    static FILE _iob[] = { *stdin, *stdout, *stderr };
    return _iob;
}
