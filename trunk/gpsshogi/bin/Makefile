GPSSHOGI_HOME = ..
include $(GPSSHOGI_HOME)/makefile.conf
-include makefile.local

#
all: mtdfstat alphabetastat sente

ifdef PROFILE
PROF = -pg -g
LDFLAGS += $(PROF)
endif

# LOADLIBES = -losl
LOADLIBES = 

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
#gcc
#GCH_INCLUDES = -I$(OSL_LIB_DIR)/.gch -Winvalid-pch
OTHERFLAGS = -pipe -Wall $(CPUOPTION)
ifdef DEBUG
CXXOPTFLAGS = -O
OTHERFLAGS += -g -DDEBUG 
else
CXXOPTFLAGS = $(RELEASE_CXX_OPTFLAGS)
OTHERFLAGS += -Winline
ifdef RELEASE
OTHERFLAGS +=  -DNDEBUG
endif
ifndef PROF
CXXOPTFLAGS += -fomit-frame-pointer
endif
endif
LDFLAGS +=  -L$(CXX_HOME)/lib -Wl,-rpath,$(CXX_HOME)/lib
endif

CXXFLAGS = -DOSL_DATADIR=\"`pwd`/../data/\"  \
	 $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(INCLUDES)

SRCS = sente.cc mtdfstat.cc alphabetastat.cc gpsshogi.cc config.cc
OBJS = $(patsubst %.cc,%.o,$(SRCS))

CC = $(CXX)
PROGRAMS = $(OBJS:.o=)

$(PROGRAMS): htmlPerformanceLog.o $(OSL_LIB_DIR)/libosl.a

sente : sente.o config.o $(OSL_LIB_DIR)/libosl.a 
	$(CXX) $(LDFLAGS) -o $@ sente.o config.o $(LOADLIBES) $(OSL_LIB_DIR)/libosl.a

clean:
	-rm *.o $(PROGRAMS)
	-rm -rf .deps

-include $(patsubst %.cc,.deps/%.cc.d,$(SRCS))
