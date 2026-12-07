libmikmod 3.3.13 (Win32 / x86 DLL)

Built from the official source release libmikmod-3.3.13.tar.gz
(https://sourceforge.net/projects/mikmod/files/libmikmod/3.3.13/)
with the CMake bundled with Visual Studio 18, Release configuration:

  cmake -A Win32 -DENABLE_SHARED=ON -DENABLE_STATIC=OFF
        -DENABLE_DSOUND=OFF -DENABLE_WINMM=OFF -DENABLE_XAUDIO2=OFF
        -DENABLE_OPENAL=OFF -DENABLE_SDL=OFF
        -DENABLE_AIFF=OFF -DENABLE_WAV=OFF -DENABLE_RAW=OFF
  cmake --build . --config Release --target mikmod

Only the built-in "nosound" driver is included; Soundgarden mixes the
module itself with VC_WriteBytes and feeds it to SDL2_mixer.

Contents:
  include\mikmod.h      public header (unchanged from the source release)
  lib\x86\mikmod.lib    import library
  lib\x86\libmikmod.dll runtime DLL, copied next to Uplink.exe by the build
  COPYING.LIB           licence (GNU LGPL 2)
