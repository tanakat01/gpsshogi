testPPair: $(Q_PPAIR_OBJS) testAll.o $(OSL_LIB_DIR)/libosl.a
	$(CXX) $(LDFLAGS) -o $@ $(Q_PPAIR_OBJS) testAll.o $(LOADLIBES) 
Q_PPAIR_OBJS = $(patsubst %.o,ppair/%.o,$(PPAIR_OBJS))
PPAIR_OBJS = pairDifferenceTest.o
#$(Q_PPAIR_OBJS) 