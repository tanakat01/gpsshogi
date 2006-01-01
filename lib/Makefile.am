AM_CXXFLAGS = -I../include -DOSL_HOME=\"$(pkgdatadir)\" -D_REENTRANT $(PTHREAD_CFLAGS)
AM_LDFLAGS  = $(PTHREAD_CFLAGS)

lib_LTLIBRARIES        = libgpsshogi.la
libgpsshogi_la_LIBADD  = $(PTHREAD_LIBS)
libgpsshogi_la_SOURCES = ppair/probability.cc ppair/table.cc ppair/pairDifference.cc \
	ppair/discriminationInstance.cc ppair/siblingUtil.cc ppair/siblingUtilGenerator.cc \
	ppair/quiescenceGenerator.cc ppair/captureAnnotations.cc \
  progress/ptypeoPosition.cc progress/progressAnalyzer.cc \
	progress/progressWeights.cc progress/ptypeRank.cc \
  stat/valarrayMatrixMultiplier.cc

