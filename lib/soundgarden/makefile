OBJECTS = soundgarden.o soundgarden_sdlmixer.o sgplaylist.o

libsoundgarden.a : $(OBJECTS)


include ../standard.mk
include ../includes.mk

CXXFLAGS += $(shell /opt/homebrew/bin/pkg-config --cflags sdl2 SDL2_mixer 2>/dev/null)
CXXFLAGS += -DUSE_SDL
