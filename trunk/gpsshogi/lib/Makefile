GPSSHOGI_HOME = ..
include $(GPSSHOGI_HOME)/makefile.conf
-include $(GPSSHOGI_HOME)/makefile.local
-include makefile.local

CXXOPTFLAGS ?= -O
OTHERFLAGS = -pipe -Wall -g $(CPUOPTION)

CXXFLAGS = -DOSL_HOME=\"`pwd`/..\" $(CXXOPTFLAGS) $(OTHERFLAGS) $(PROF) $(INCLUDES)
all : phony-mkdir libgpsshogi.a

STAT_OBJS = diagonalPreconditioner.o  iterativeLinearSolver.o \
	preconditioner.o matrixMultiplier.o sparseRegressionMultiplier.o \
	twoDimensionalStatistics.o
PPAIR_OBJS = probability.o table.o pairDifference.o activity.o \
	discriminationInstance.o siblingUtil.o siblingUtilGenerator.o \
	quiescenceGenerator.o captureAnnotations.o
EXPERIMENTAL_OBJS = rotBitmapEffect.o xmmEffect.o effect.o 

OBJS = 	$(patsubst %.o,stat/%.o,$(STAT_OBJS)) \
	$(patsubst %.o,ppair/%.o,$(PPAIR_OBJS))

phony-mkdir:
	-mkdir stat ppair > /dev/null 2>&1 
libgpsshogi.a : $(OBJS)
	-rm $@
	$(ARC) $@ $(OBJS)
	-$(RANLIB) $@

clean: 
	-rm -f core *.o $(OBJS) $(PROGNAME) nohup.out
	-rm -rf .deps
distclean: clean 
	rm -f *~
