GPSSHOGI_HOME = ../../../gpsshogi

-include makefile.local
include $(GPSSHOGI_HOME)/makefile.conf

OTHERFLAGS = -g -pipe $(CPUOPTION)
ifdef DEBUG
CXXOPTFLAGS = -O0
OTHERFLAGS += -DDEBUG
else
CXXOPTFLAGS = -O2
WARNING_FLAGS += $(WARN_INLINE)
ifdef RELEASE
OTHERFLAGS +=  -DNDEBUG
endif
ifdef PROFILE
OTHERFLAGS +=  -DNDEBUG
endif
endif

WARNING_FLAGS += -Wno-sign-compare

CXXFLAGS = $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(WARNING_FLAGS) $(INCLUDES)
INCLUDES += -I.

all: libtcpcluster.a

CC = $(CXX)

OBJS = slaveManager.o coordinator.o usiSlave.o usiServer.o usiStatus.o \
  interimReport.o searchTree.o searchNode.o logging.o upStream.o csaServer.o \
  inaniwa.o
SRCS = $(OBJS:.o=.cc)

libtcpcluster.a : $(OBJS)
	-rm $@
	$(ARC) $@ $(OBJS)
	-$(RANLIB) $@

clean: 
	-rm -f core $(OBJS) *.o $(PROGRAMS) nohup.out *~
	-rm -rf .deps
distclean: clean 
	rm -f *~

-include $(patsubst %.cc,.deps/%.cc.d,$(SRCS))
