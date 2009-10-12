GPSSHOGI_HOME = ..
ifdef PROFILE
RELEASE = true
endif

-include makefile.local
include $(GPSSHOGI_HOME)/makefile.conf

#
all:
	$(MAKE) -C $(GPSSHOGI_HOME) update-revision
	$(MAKE) programs
programs: gpsshogi gpsusi alphabetastat brinkmate

ifdef PROFILE
PROF = $(PROFILE_FLAGS)
LDFLAGS += $(PROF)
endif

LOADLIBES += -lboost_thread$(BOOST_POSTFIX_MT) -lboost_program_options$(BOOST_POSTFIX) -lpthread

## #gcc
OTHERFLAGS = -pipe $(CPUOPTION)
ifdef DEBUG
CXXOPTFLAGS = -O
OTHERFLAGS += -g -DDEBUG 
else
CXXOPTFLAGS = $(RELEASE_CXX_OPTFLAGS)
WARNING_FLAGS += $(WARN_INLINE)
ifdef RELEASE
OTHERFLAGS +=  -DNDEBUG
endif
ifndef PROF
CXXOPTFLAGS += -fomit-frame-pointer
endif
endif

CXXFLAGS = $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(WARNING_FLAGS) $(INCLUDES)

PROGRAM_SRCS = gpsshogi.cc gpsusi.cc alphabetastat.cc brinkmate.cc
SRCS = $(PROGRAM_SRCS) 
OBJS = $(patsubst %.cc,%.o,$(SRCS))

CC = $(CXX)
PROGRAMS = $(PROGRAM_SRCS:.cc=)
OSL_HOME_FLAGS = -DOSL_HOME=\"$(shell dirname `dirname \`pwd\``)/osl\"

gpsone: gpsone.cc gpsone.gcda gpsshogi.cc gpsoneprof
	$(CXX) -o $@ $(CXXFLAGS) $(OSL_HOME_FLAGS) $(PROFILE_USE) $(LDFLAGS) $< $(LDLIBS) $(FILE_TCMALLOC) $(LOADLIBES)
gpsoneprof: gpsone.cc gpsshogi.cc
	$(CXX) -o $@ $(CXXFLAGS) $(OSL_HOME_FLAGS) $(PROFILE_GENERATE) $(LDFLAGS) $< $(LDLIBS) $(FILE_TCMALLOC) $(LOADLIBES)
gpsone-static: gpsone.cc gpsshogi.cc
	$(CXX) -o $@ $(CXXFLAGS) $(OSL_HOME_FLAGS) $(LDFLAGS) $< $(LDLIBS) $(FILE_TCMALLOC)  $(LOADLIBES)

gpsusione: gpsusione.cc gpsusione.gcda gpsusi.cc gpsusioneprof
	$(CXX) -o $@ $(CXXFLAGS) $(OSL_HOME_FLAGS) $(PROFILE_USE) $(LDFLAGS) $< $(LDLIBS) $(FILE_TCMALLOC) $(LOADLIBES) -ltbb
gpsusioneprof: gpsusione.cc gpsusi.cc
	$(CXX) -o $@ $(CXXFLAGS) $(OSL_HOME_FLAGS) $(PROFILE_GENERATE) $(LDFLAGS) $< $(LDLIBS) $(FILE_TCMALLOC) $(LOADLIBES) -ltbb
gpsusione-static: gpsusione.cc gpsusi.cc
	$(CXX) -o $@ $(CXXFLAGS) $(OSL_HOME_FLAGS) $(LDFLAGS) $< $(LDLIBS) $(FILE_TCMALLOC)  $(LOADLIBES) -ltbb

run-profile: gpsoneprof
	./gpsoneprof -e test --benchmark-more=16 -B45	
run-profile-mp: gpsoneprof
	./gpsoneprof -e test --benchmark-more=16 -B45 -N1
update-gpsone:
	-rm gpsoneprof gpsone gpsone.gcda 
	$(MAKE) gpsoneprof RELEASE=t RELEASE_CXX_OPTFLAGS="-O3 -funroll-loops"
	$(MAKE) run-profile
	$(MAKE) gpsone RELEASE=t RELEASE_CXX_OPTFLAGS="-O3 -funroll-loops"

run-profile-usi: gpsusioneprof
	./gpsusioneprof --profile --benchmark-more=16 --benchmark-seconds=45
update-gpsusione:
	-rm gpsusioneprof gpsusione gpsusione.gcda 
	$(MAKE) gpsusioneprof RELEASE=t
	$(MAKE) run-profile-usi
	$(MAKE) gpsusione RELEASE=t

gpsusi gpsshogi alphabetastat brinkmate: $(FILE_OSL_ALL)
gpsusi: gpsusi.o $(FILE_OSL_ALL)
	$(CXX) -o $@ $(CXXFLAGS) $(OSL_HOME_FLAGS) $(LDFLAGS) $^ $(LDLIBS) $(FILE_TCMALLOC) $(LOADLIBES) -ltbb

clean:
	-rm *.o $(PROGRAMS)
	-rm -rf .deps

light-clean:
	-rm -rf .deps .objs .gch 

-include $(patsubst %.cc,.deps/%.cc.d,$(SRCS))

.PHONY: all clean light-clean run-profile run-profile-mp run-profile-usi update-gpsusione
