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

SRCS = count.cc showDifferences.cc weightanalyzer.cc 

all: pairanalyzer

CC = $(CXX)

clean: 
	rm -f core *.o $(PROGNAME) nohup.out *~
distclean: clean 
	rm -f *~

count200000.txt:
	time ./count -N 200000 -o $@

-include $(patsubst %.cc,.deps/%.d,$(SRCS))
