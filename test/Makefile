GPSSHOGI_HOME = ..
-include makefile.local
-include $(GPSSHOGI_HOME)/makefile.conf

INCLUDES += -I$(OSL_HOME)/test
CXXFLAGS =  -DOSL_HOME=\"$(shell dirname `pwd`)\" $(PROF) $(GCH_INCLUDES) $(INCLUDES)
LOADLIBES = -lgpsshogi -losl -lcppunit -lm 

Q_PPAIR_OBJS = $(patsubst %.o,ppair/%.o,$(PPAIR_OBJS))
PPAIR_OBJS = pairDifferenceTest.o
#$(Q_PPAIR_OBJS) 

OBJS = testAll.o $(Q_PPAIR_OBJS)
SRCS = $(patsubst %.o,%.cc,$(OBJS))

testPPair: $(Q_PPAIR_OBJS) testAll.o $(GPSSHOGI_HOME)/lib/libgpsshogi.a $(OSL_LIB_DIR)/libosl.a
	$(CXX) $(LDFLAGS) -o $@ $(Q_PPAIR_OBJS) testAll.o $(LOADLIBES) 

-include $(patsubst %.cc,.deps/%.cc.d,$(SRCS))
