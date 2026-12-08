@echo off
rem Builds file_shredder.dll with the Visual Studio compiler.
rem Run from an "x86 Native Tools Command Prompt for VS" (the game is 32-bit).
cl /nologo /O2 /LD /I..\..\..\uplink\src\modapi file_shredder.c /Fe:file_shredder.dll
