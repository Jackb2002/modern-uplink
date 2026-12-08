#!/bin/sh
# Builds file_shredder.dylib on macOS (or file_shredder.so on Linux).
set -e
cd "$(dirname "$0")"
if [ "$(uname)" = "Darwin" ]; then
  cc -O2 -dynamiclib -I../../../uplink/src/modapi file_shredder.c -o file_shredder.dylib
else
  cc -O2 -shared -fPIC -I../../../uplink/src/modapi file_shredder.c -o file_shredder.so
fi
