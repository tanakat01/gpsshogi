#
all: mtdfstat

CXX      ?= g++
OSL_HOME=../..
OSL_ADD_INCLUDE_DIR=$(OSL_HOME)/include
OSL_INCLUDE_DIR=$(OSL_ADD_INCLUDE_DIR)/osl
INCLUDES = -I$(OSL_ADD_INCLUDE_DIR)
ifdef RELEASE
OSL_LIB_DIR=$(OSL_HOME)/release
else
DEBUG = true
OSL_LIB_DIR=$(OSL_HOME)/lib
endif

LDFLAGS =  -L$(OSL_LIB_DIR) -Wl,-rpath,/usr/local/lib
LOADLIBES = $(OSL_LIB_DIR)/libosl.a -lm

ifeq ($(CXX),icc)
INCLUDES += -I/usr/local/include
ifdef DEBUG
CXXOPTFLAGS = -O -w1  -DDEBUG
else
CXXOPTFLAGS = -O3 -w1 -ipo_c -ipo_obj -unroll8 -DNDEBUG #-wp_ipo -prof_use
endif
LDFLAGS +=  -L/opt/intel/compiler70/ia32/lib
else
ifdef DEBUG
CXXOPTFLAGS =-pipe -Wall  -O -pipe -Wall -g -DDEBUG
else
CXXOPTFLAGS = -pipe -Wall -O3 -frename-registers -funroll-loops -march=athlon -fomit-frame-pointer -finline-limit=4000 -DNDEBUG
endif
LDFLAGS =  -L/usr/local/lib  -Wl,-rpath,/usr/local/lib
endif

ifdef PROFILE
PROF = -pg -g
endif
CXXFLAGS =  $(PROF) $(CXXOPTFLAGS) $(INCLUDES)

OBJS = simpleMtdfstat.o mtdfstat.o pairstat.o printMove.o generatorstat.o
SRCS = $(patsubst %.o,%.cc,$(OBJS))

GXX?=g++

CC = $(CXX)

mtdfstat: $(OSL_LIB_DIR)/libosl.a
simpleMtdfstat: $(OSL_LIB_DIR)/libosl.a
pairstat: $(OSL_LIB_DIR)/libosl.a

.deps/%.d: %.cc
	if [ ! -d .deps ]; then mkdir .deps; fi; \
	set -e; $(GXX) -MM $(CXXFLAGS) $< \
		| sed 's/\($$*\)\.o[ :]*/\1.o $(subst /,\/,$@) : /g' > $@; \
		  [ -r $@ ] || rm -f $@
-include $(patsubst %.cc,.deps/%.d,$(SRCS))
