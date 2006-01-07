SUBDIRS = . gui

AM_CXXFLAGS = -I$(top_srcdir)/include \
							-DOSL_HOME=\"$(pkgdatadir)\" -D_REENTRANT $(PTHREAD_CFLAGS)
AM_LDFLAGS  = $(PTHREAD_CFLAGS)

lib_LTLIBRARIES        = libgpsshogi.la
libgpsshogi_la_LIBADD  = $(PTHREAD_LIBS)
libgpsshogi_la_SOURCES = ppair/probability.cc ppair/table.cc ppair/pairDifference.cc \
	ppair/discriminationInstance.cc ppair/siblingUtil.cc ppair/siblingUtilGenerator.cc \
	ppair/quiescenceGenerator.cc ppair/captureAnnotations.cc \
  progress/ptypeoPosition.cc progress/progressAnalyzer.cc \
	progress/progressWeights.cc progress/ptypeRank.cc \
  stat/valarrayMatrixMultiplier.cc

nobase_include_HEADERS = ../include/gpsshogi/gui/board.h \
../include/gpsshogi/gui/util.h \
../include/osl/ppair/captureAnnotations.h \
../include/osl/ppair/discriminationInstance.h \
../include/osl/ppair/indexList.h \
../include/osl/ppair/instanceGenerator.h \
../include/osl/ppair/pairDifference.h \
../include/osl/ppair/probability.h \
../include/osl/ppair/quiescenceGenerator.h \
../include/osl/ppair/readme.h \
../include/osl/ppair/siblingPolicy.h \
../include/osl/ppair/siblingUtil.h \
../include/osl/ppair/siblingUtilGenerator.h \
../include/osl/ppair/table.h \
../include/osl/progress/progressAnalyzer.h \
../include/osl/progress/progressWeights.h \
../include/osl/progress/ptypeRank.h \
../include/osl/progress/ptypeoPosition.h \
../include/osl/stat/discriminationInstance.h \
../include/osl/stat/sliceIterator.h \
../include/osl/stat/valarrayMatrix.h \
../include/osl/stat/valarrayMatrixMultiplier.h \
../include/osl/stl/gnu_pool_alloc.h

