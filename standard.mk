export CC = clang
export CXX = clang++
RMF = rm -f
#CXXFLAGS += -g
#CXXFLAGS += -DSLASHER -D_DEBUG
#CXXFLAGS += -I/usr/X11R6/include -D_REENTRANT -fvisibility=default
CXXFLAGS += -D_REENTRANT -fvisibility=default
CXXFLAGS += -O2
CXXFLAGS += -Wno-deprecated-declarations -Wno-write-strings -std=c++14

%.o: %.cpp
	$(CXX) -c $(CXXFLAGS) -o $@ $<

clean:
	-$(RMF) *.a *.o *.lib 

%.a: 
	-$(RMF) $@
	$(AR) rvs $@ $+

