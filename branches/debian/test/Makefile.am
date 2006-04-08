SUBDIRS = ppair stat .

include test.am

noinst_LTLIBRARIES    += libtestAll.la libtestOne.la
libtestAll_la_SOURCES = testAll.cc
libtestAll_CXXFLAGS   = $(AM_CXXFLAGS)

check_PROGRAMS += testAll testPPair testStat

testAll_SOURCES    = testAll.cc
testAll_LDADD      = libtestAll.la libtest.la $(LDADD)
testAll_CXXFLAGS   = $(AM_CXXFLAGS)

testPPair_SOURCES  = 
testPPair_LDADD    = libtestAll.la libppair.la
testPPair_CXXFLAGS = $(AM_CXXFLAGS)

testStat_SOURCES  = 
testStat_LDADD    = libtestAll.la libstat.la
testStat_CXXFLAGS = $(AM_CXXFLAGS)

