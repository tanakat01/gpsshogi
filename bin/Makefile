GPSSHOGI_HOME = ..
-include makefile.local
include $(GPSSHOGI_HOME)/makefile.conf

#
all: mtdfstat alphabetastat gpsshogi brinkmate

ifdef PROFILE
PROF = -pg -g
LDFLAGS += $(PROF)
endif

# LOADLIBES += -losl
LOADLIBES += -lboost_thread -lpthread

## #gcc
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

PROGRAM_SRCS = sente.cc mtdfstat.cc alphabetastat.cc gpsshogi.cc config.cc brinkmate.cc
SRCS = $(PROGRAM_SRCS) htmlPerformanceLog.cc textPerformanceLog.cc
OBJS = $(patsubst %.cc,%.o,$(SRCS))

CC = $(CXX)
PROGRAMS = $(PROGRAM_SRCS:.cc=)

$(PROGRAMS): htmlPerformanceLog.o textPerformanceLog.o $(OSL_LIB_DIR)/libosl.a

sente : sente.o config.o $(OSL_LIB_DIR)/libosl.a 
	$(CXX) $(LDFLAGS) -o $@ sente.o config.o $(LOADLIBES) $(OSL_LIB_DIR)/libosl.a

clean:
	-rm *.o $(PROGRAMS)
	-rm -rf .deps

light-clean:
	-rm -rf .deps .objs .gch 

-include $(patsubst %.cc,.deps/%.cc.d,$(SRCS))
