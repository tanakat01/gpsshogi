OSL_HOME = ../..
-include $(OSL_HOME)/makefile.local
-include makefile.local
include $(OSL_HOME)/makefile.conf

# type make RELEASE=yes to build optimized programs
# type make DEBUG=true to build programs for debugging

ifdef DEBUG
CXXOPTFLAGS = -O0
OTHERFLAGS = -pipe -Wall $(CXXOPTFLAGS) -g -DDEBUG
else
CXXOPTFLAGS = -O2 -frename-registers -funroll-loops 
OTHERFLAGS = -pipe -Wall $(CXXOPTFLAGS) -march=$(CPUTYPE) -fomit-frame-pointer -finline-limit=2000
ifdef RELEASE
OTHERFLAGS += -DNDEBUG
endif
endif
LDFLAGS +=  -L/usr/local/lib -Wl,-rpath,/usr/local/lib

CXXFLAGS = $(PROF) $(INCLUDES) $(OTHERFLAGS)

SRCS = getRpData2.cc
PROGRAMS = $(SRCS:.cc=)

all: $(PROGRAMS)
$(PROGRAMS): $(OSL_LIB_DIR)/libosl.a

CC = $(CXX)

clean: 
	-rm -f core *.o $(PROGRAMS) nohup.out *~
	-rm -rf .deps
distclean: clean 
	rm -f *~

-include $(patsubst %.cc,.deps/%.d,$(SRCS))
