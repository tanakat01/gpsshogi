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

L_FLAGS =  -L$(OSL_LIB_DIR) -Wl,-rpath,/usr/local/lib
L_POSTFLAGS = -lm 

ifeq ($(CXX),icc)
INCLUDES += -I/usr/local/include
ifdef DEBUG
CXXOPTFLAGS = -O
PROF = -w1 $(CXXOPTFLAGS)  -DDEBUG
else
CXXOPTFLAGS = -O3
PROF = -w1 $(CXXOPTFLAGS) -ipo_c -ipo_obj -unroll8 -DNDEBUG #-wp_ipo -prof_use
endif
L_FLAGS +=  -L/opt/intel/compiler70/ia32/lib
else
ifdef DEBUG
CXXOPTFLAGS = -O0
PROF = -pipe -Wall $(CXXOPTFLAGS) -g -DDEBUG # -Wno-non-template-friend
else
CXXOPTFLAGS = -O2 -frename-registers -funroll-loops 
#
PROF = -pipe -Wall $(CXXOPTFLAGS) -march=athlon -fomit-frame-pointer -finline-limit=2000 -DNDEBUG
#-finline-limit=600
# PROF = -Wall -Wno-non-template-friend -O6 -march=athlon -fomit-frame-pointer -freg-struct-return -DNDEBUG
# PROF = -Wall -Wno-non-template-friend -O3 -finline-limit=9600 -DNDEBUG
endif
L_FLAGS =  -L/usr/local/lib  -Wl,-rpath,/usr/local/lib
endif

ifdef PROFILE
PROF = -Wall -Wno-non-template-friend -O6 -march=athlon -finline-limit=600 -DNDEBUG -pg
endif
CXXFLAGS =  $(PROF) $(INCLUDES)

OBJS = simpleMtdfstat.o mtdfstat.o pairstat.o
SRCS = $(patsubst %.o,%.cc,$(OBJS))

GXX?=g++

CC = $(CXX)
LDFLAGS = $(L_FLAGS) 
LOADLIBES = $(OSL_LIB_DIR)/libosl.a $(L_POSTFLAGS)

mtdfstat: $(OSL_LIB_DIR)/libosl.a
simpleMtdfstat: $(OSL_LIB_DIR)/libosl.a
pairstat: $(OSL_LIB_DIR)/libosl.a

.deps/%.d: %.cc
	mkdir .deps > /dev/null 2>&1; \
	set -e; $(GXX) -MM $(CXXFLAGS) $< \
		| sed 's/\($$*\)\.o[ :]*/\1.o $(subst /,\/,$@) : /g' > $@; \
		  [ -s $@ ] || rm -f $@
-include $(patsubst %.cc,.deps/%.d,$(SRCS))
