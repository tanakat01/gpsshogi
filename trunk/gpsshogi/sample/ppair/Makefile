# Makefile.mf

CXX      = g++
GXX	 = g++
# type make RELEASE=yes to build optimized programs
OSL_ROOT = ../..
ifdef RELEASE
OSL_LIB_DIR=$(OSL_ROOT)/release
else
DEBUG = true
OSL_LIB_DIR=$(OSL_ROOT)/lib
endif

OSL_ADD_INCLUDE_DIR=$(OSL_ROOT)/include
OSL_INCLUDE_DIR=$(OSL_ADD_INCLUDE_DIR)/osl
INCLUDES = -I$(OSL_ADD_INCLUDE_DIR)

LDFLAGS =  -L$(OSL_LIB_DIR)
LOADLIBES = $(OSL_LIB_DIR)/libosl.a -lm 

ifdef DEBUG
CXXOPTFLAGS = -O
OTHERFLAGS = -pipe -Wall $(CXXOPTFLAGS) -g -DDEBUG
else
CXXOPTFLAGS = -O2 -frename-registers -funroll-loops 
OTHERFLAGS = -pipe -Wall $(CXXOPTFLAGS) -march=athlon -fomit-frame-pointer -finline-limit=2000 -DNDEBUG
endif
LDFLAGS +=  -L/usr/local/lib -Wl,-rpath,/usr/local/lib

CXXFLAGS =   -DJOSEKIFILE=\"`pwd`/joseki.dat\" $(PROF) $(INCLUDES) $(OTHERFLAGS)

SRCS = pairanalyzer.cc makeProbTable.cc evalState.cc showDifferences.cc \
	weightanalyzer.cc evalStatesByWeights.cc

all: pairanalyzer makeProbTable evalState

CC = $(CXX)

clean: 
	rm -f core *.o $(PROGNAME) nohup.out *~
distclean: clean 
	rm -f *~

.deps/%.d: %.cc
	if [ ! -d .deps ]; then mkdir .deps; fi; \
	set -e; $(GXX) -MM $(CXXFLAGS) $< \
		| sed 's/\($$*\)\.o[ :]*/\1.o $(subst /,\/,$@) : /g' > $@; \
		  [ -r $@ ] || rm -f $@
-include $(patsubst %.cc,.deps/%.d,$(SRCS))
