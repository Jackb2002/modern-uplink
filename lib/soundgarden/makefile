OBJECTS = soundgarden.o soundgarden_sdlmixer.o sgplaylist.o

libsoundgarden.a : $(OBJECTS)


include ../standard.mk
include ../includes.mk

CXXFLAGS += $(shell pkg-config --cflags sdl2 SDL2_mixer)
CXXFLAGS += -DUSE_SDL
