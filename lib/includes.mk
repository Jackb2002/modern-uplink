LIBS=tosser gucci eclipse bungle redshirt slasher mmgr
#CONTRIBDIR = ../../../contrib
CONTRIBDIR = ../../contrib
INSTALLDIR = $(CONTRIBDIR)/install
BREW_PREFIX = $(shell brew --prefix)
INCLUDES += $(LIBS:%=-I../%)
INCLUDES += -I../../compat
INCLUDES += -I$(BREW_PREFIX)/include
INCLUDES += -I$(BREW_PREFIX)/include/SDL2
INCLUDES += -I$(BREW_PREFIX)/include/freetype2
#INCLUDES += -I$(INSTALLDIR)/include/gltt
INCLUDES += -I$(CONTRIBDIR)
CXXFLAGS += $(INCLUDES)
CXXFLAGS += -g
