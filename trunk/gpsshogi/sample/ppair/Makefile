OSL_HOME = ../..
include $(OSL_HOME)/makefile.conf
-include $(OSL_HOME)/makefile.local
-include makefile.local

LOADLIBES = -losl -lm 

ifdef DEBUG
CXXOPTFLAGS += -O
OTHERFLAGS += -pipe -Wall $(CXXOPTFLAGS) -g -DDEBUG
else
CXXOPTFLAGS += -O2 -frename-registers -funroll-loops 
OTHERFLAGS += -pipe -Wall $(CXXOPTFLAGS) -march=$(CPUTYPE) -fomit-frame-pointer -finline-limit=2000
ifdef RELEASE
OTHERFLAGS += -DNDEBUG
endif
endif
LDFLAGS +=  -L/usr/local/lib -Wl,-rpath,/usr/local/lib

CXXFLAGS =   -DJOSEKIFILE=\"`pwd`/joseki.dat\" $(PROF) $(INCLUDES) $(OTHERFLAGS)

SRCS = count.cc showDifferences.cc learn.cc
# weightanalyzer.cc 
PROGRAMS = $(SRCS:.cc=)

all: $(PROGRAMS)

CC = $(CXX)

clean: 
	rm -f core *.o $(PROGRAMS) nohup.out *~
distclean: clean 
	rm -f *~

learn: learn.o
	$(GXX) -pthread $(CXXFLAGS) $(LDFLAGS) -o $@ $< $(LOADLIBES) -lboost_thread

count200000-20.txt:
	time ./count -m 20 -N 200000 -o $@

-include $(patsubst %.cc,.deps/%.d,$(SRCS))
