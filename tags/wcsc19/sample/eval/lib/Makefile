GPSSHOGI_HOME = ../../..
include $(GPSSHOGI_HOME)/makefile.conf
-include makefile.local

OTHERFLAGS = -g -pipe $(CPUOPTION)
ifdef DEBUG
CXXOPTFLAGS = -O0
OTHERFLAGS += -DDEBUG
else
CXXOPTFLAGS = $(RELEASE_CXX_OPTFLAGS)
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

all: libeval.a

CC = $(CXX)

OBJS = quiesce.o analyzer.o sparseIRLS.o pvFile.o pvGenerator.o \
	qMultiplier.o l1Ball.o rotateRecord.o \
	eval/eval.o eval/evalFactory.o eval/kingEval.o \
	eval/ptypeAttacked.o eval/fromEffect.o eval/piecePair.o \
	eval/progress.o eval/pin.o eval/pieceStand.o \
	eval/mobility.o eval/minorPiece.o eval/majorPiece.o \
	eval/progressFeature.o eval/openMidEnding.o \
	eval/openMid2Ending.o eval/ptypeEval.o
SRCS = $(OBJS:.o=.cc)

libeval.a : $(OBJS)
	-rm $@
	$(ARC) $@ $(OBJS)
	-$(RANLIB) $@

clean: 
	-rm -f core $(OBJS) *.o $(PROGRAMS) nohup.out *~
	-rm -rf .deps
distclean: clean 
	rm -f *~

-include $(patsubst %.cc,.deps/%.cc.d,$(SRCS))
