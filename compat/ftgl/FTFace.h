/* Compatibility stub for FTFace removed in FTGL 2.1.3.
   The Uplink code constructs FTGLBitmapFont directly from filename anyway;
   FTFace is only used to test whether a font file is valid. */
#pragma once
#include <ftgl/FTGLBitmapFont.h>

class FTFace {
public:
    explicit FTFace(const char *filename) {
        FTGLBitmapFont probe(filename);
        _error = probe.Error();
    }
    int Error() const { return _error; }
private:
    int _error;
};
