GPSSHOGI_HOME = ..
-include makefile.local
include $(GPSSHOGI_HOME)/makefile.conf

#
all: mtdfstat alphabetastat sente

ifdef PROFILE
PROF = -pg -g
LDFLAGS += $(PROF)
endif

# LOADLIBES = -losl
LOADLIBES = 

## #gcc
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
