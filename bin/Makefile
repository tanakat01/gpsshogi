OSL_HOME = ../..
-include $(OSL_HOME)/makefile.local
-include makefile.local
#
all: mtdfstat checkstat

CPUTYPE  ?= athlon
GXX	 ?= g++
CXX      ?= $(GXX)
CXX_HOME ?= /usr/local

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
# -O3 と -Winline の組み合わせは無用の警告がでるようだ (gcc 3.3)
CXXOPTFLAGS = -O2 -frename-registers -funroll-loops -march=athlon -finline-limit=8000
OTHERFLAGS = -pipe -Wall -Winline -DNDEBUG
ifndef PROF
CXXOPTFLAGS += -fomit-frame-pointer
endif
endif
LDFLAGS +=  -L/usr/local/lib  -Wl,-rpath,/usr/local/lib
endif

CXXFLAGS =  $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(INCLUDES)

OBJS = simpleMtdfstat.o mtdfstat.o pairstat.o printMove.o generatorstat.o \
	checkstat.o
SRCS = $(patsubst %.o,%.cc,$(OBJS))

CC = $(CXX)

$(OBJS:.o=): $(OSL_LIB_DIR)/libosl.a

.deps/%.d: %.cc
	if [ ! -d .deps ]; then mkdir .deps; fi; \
	set -e; $(GXX) -MM $(CXXFLAGS) $< \
		| sed 's/\($$*\)\.o[ :]*/\1.o $(subst /,\/,$@) : /g' > $@; \
		  [ -r $@ ] || rm -f $@
-include $(patsubst %.cc,.deps/%.d,$(SRCS))
