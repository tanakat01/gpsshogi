GPSSHOGI_HOME = ../..
include $(GPSSHOGI_HOME)/makefile.conf
-include makefile.local

# type make RELEASE=yes to build optimized programs
# type make DEBUG=yes to build programs for debugging

LDFLAGS += -L$(OSL_LIB_DIR) `Magick++-config --ldflags` 
LOADLIBES += -lm -lboost_thread$(BOOST_POSTFIX_MT) -lboost_program_options$(BOOST_POSTFIX) -lboost_filesystem$(BOOST_POSTFIX) `Magick++-config --libs`
CXXOPTFLAGS += `Magick++-config --cppflags`

ifndef RELEASE
CXXOPTFLAGS ?= -O -DDEBUG
else
CXXOPTFLAGS = $(RELEASE_CXX_OPTFLAGS) -DNDEBUG
endif

ifneq ($(CXX),icc)
## gcc
ifdef RELEASE
WARNING_FLAGS += -Werror $(WARN_INLINE)
else
OTHERFLAGS = $(DEBUGFLAGS)
endif
OTHERFLAGS += -pipe $(CPUOPTION)
ifndef PROF
CXXOPTFLAGS += -fomit-frame-pointer
endif
endif

CXXFLAGS =  -DOSL_HOME=\"$(shell dirname `pwd`)\" $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) \
	$(GCH_INCLUDES) $(INCLUDES) $(ADDITIONALFLAGS)

SRCS = pos2img.cc
PROGRAMS = $(SRCS:.cc=) 
CC = $(CXX)

.PHONY: all
all: $(PROGRAMS)

$(PROGRAMS): $(FILE_OSL_BOARD)

.PHONY: clean
clean: 
	rm -f core *.o */*.o $(PROGRAMS) nohup.out *~
.PHONY: distclean
distclean: clean 
	rm -f *~
