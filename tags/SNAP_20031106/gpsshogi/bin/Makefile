OSL_HOME = ../../../osl
include $(OSL_HOME)/makefile.conf
-include $(OSL_HOME)/makefile.local
-include makefile.local

#
all: mtdfstat alphabetastat sente

ifdef PROFILE
PROF = -pg -g
LDFLAGS += $(PROF)
endif

LOADLIBES = -losl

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
OTHERFLAGS = -pipe -Wall -march=$(CPUTYPE)
ifdef DEBUG
CXXOPTFLAGS = -O
OTHERFLAGS += -g -DDEBUG 
else
# -O3 と -Winline の組み合わせは無用の警告がでるようだ (gcc 3.3)
CXXOPTFLAGS = -O2 -frename-registers -funroll-loops -finline-limit=8000
OTHERFLAGS += -Winline
ifdef RELEASE
OTHERFLAGS +=  -DNDEBUG
endif
ifndef PROF
CXXOPTFLAGS += -fomit-frame-pointer
endif
endif
LDFLAGS +=  -L/usr/local/lib  -Wl,-rpath,/usr/local/lib
endif

CXXFLAGS = -DJOSEKIFILE=\"`pwd`/../data/joseki.dat\"  \
	 $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(INCLUDES)

SRCS = sente.cc mtdfstat.cc alphabetastat.cc
OBJS = $(patsubst %.cc,%.o,$(SRCS))

CC = $(CXX)
PROGRAMS = $(OBJS:.o=)

$(PROGRAMS): htmlPerformanceLog.o $(OSL_LIB_DIR)/libosl.a

sente : sente.o config.o $(OSL_LIB_DIR)/libosl.a 
	$(CXX) $(LDFLAGS) -o $@ sente.o config.o $(LOADLIBES) 

-include $(patsubst %.cc,.deps/%.d,$(SRCS))
