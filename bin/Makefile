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

ifdef PROFILE
PROF = -pg -g
LDFLAGS += $(PROF)
endif

LDFLAGS +=  -L$(OSL_LIB_DIR)
LOADLIBES = $(OSL_LIB_DIR)/libosl.a -lm

ifeq ($(CXX),icc)
INCLUDES += -I/usr/local/include
ifdef DEBUG
CXXOPTFLAGS = -O
OTHERFLAGS = -w1  -DDEBUG
else
CXXOPTFLAGS = -O3 -ipo_c -ipo_obj -unroll8
OTHERFLAGS =  -w1 -DNDEBUG #-wp_ipo -prof_use
endif
LDFLAGS +=  -L/opt/intel/compiler70/ia32/lib
else
ifdef DEBUG
CXXOPTFLAGS =  -O -pipe 
OTHERFLAGS = -pipe -Wall -g -DDEBUG 
else
CXXOPTFLAGS = -O3 -frename-registers -funroll-loops -march=athlon -finline-limit=4000
OTHERFLAGS = -pipe -Wall -DNDEBUG
ifndef PROF
CXXOPTFLAGS += -fomit-frame-pointer
endif
endif
LDFLAGS +=  -L/usr/local/lib  -Wl,-rpath,/usr/local/lib
endif

CXXFLAGS =  $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(INCLUDES)

OBJS = simpleMtdfstat.o mtdfstat.o pairstat.o printMove.o generatorstat.o \
	checkstate.o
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
