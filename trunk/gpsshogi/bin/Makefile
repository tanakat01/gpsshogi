#
all: mtdfstat

CXX      ?= g++
OSL_HOME=../..
OSL_ADD_INCLUDE_DIR=$(OSL_HOME)/include
OSL_INCLUDE_DIR=$(OSL_ADD_INCLUDE_DIR)/osl
OSL_LIB_DIR=$(OSL_HOME)/lib
INCLUDES = -I$(OSL_ADD_INCLUDE_DIR)

L_FLAGS =  -L$(OSL_LIB_DIR) -Wl,-rpath,/usr/local/lib
L_POSTFLAGS = -lm 

PROF = -O2 -march=athlon -finline-limit=2400 -DNDEBUG
#PROF = -O3 -march=athlon -finline-limit=2400 -DNDEBUG
CXXFLAGS =  $(PROF) $(INCLUDES)

OBJS = mtdfstat.o
SRCS = $(patsubst %.o,%.cc,$(OBJS))

GXX?=g++

CC = $(CXX)
LDFLAGS = $(L_FLAGS) 
LOADLIBES = $(OSL_LIB_DIR)/libosl.a $(L_POSTFLAGS)

mtdfstat: $(OSL_LIB_DIR)/libosl.a

.deps/%.d: %.cc
	mkdir .deps > /dev/null 2>&1; \
	set -e; $(GXX) -MM $(CXXFLAGS) $< \
		| sed 's/\($$*\)\.o[ :]*/\1.o $(subst /,\/,$@) : /g' > $@; \
		  [ -s $@ ] || rm -f $@
-include $(patsubst %.cc,.deps/%.d,$(SRCS))
