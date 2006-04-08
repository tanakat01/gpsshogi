AM_CXXFLAGS = $(CUSTOM_FLAGS) \
							-I$(top_srcdir)/include -DOSL_HOME=\"$(pkgdatadir)\" \
							-D_REENTRANT $(PTHREAD_CFLAGS) \
							-DQT_THREAD_SUPPORT -DQT_SHARED -DQT_TABLET_SUPPORT
# -DQT_DEBUG
QT_LDFLAGS = -L/usr/share/qt3/lib
AM_LDFLAGS  = $(QT_LDFLAGS) $(PTHREAD_CFLAGS)

INCPATH  = -I/usr/include/qt3
#INCPATH  = -I/usr/share/qt3/mkspecs/default -I/usr/include/qt3


lib_LTLIBRARIES = libgpsshogigui.la
libgpsshogigui_la_CXXFLAGS = $(INCPATH) $(AM_CXXFLAGS)
libgpsshogigui_la_LIBADD   = $(PTHREAD_LIBS)
libgpsshogigui_la_SOURCES  = qmake_image_collection.cpp \
														 moc_board.cpp \
														 board.cc editboard.cc moc_editboard.cpp util.cc
														
nobase_include_HEADERS    = $(top_srcdir)/include/gpsshogi/gui/board.h \
												    $(top_srcdir)/include/gpsshogi/gui/editboard.h \
														$(top_srcdir)/include/gpsshogi/gui/util.h


# convenience library
#noinst_LTLIBRARIES = libgpsshogigui_mocs.la
#libgpsshogigui_mocs_la_SOURCES = $(top_srcdir)/include/gpsshogi/gui/board.h \
#																 moc_board.cpp
#libgpsshogigui_mocs_la_CXXFLAGS = $(INCPATH) $(AM_CXXFLAGS)


# MOC
moc_board.cpp : $(top_srcdir)/include/gpsshogi/gui/board.h
	$(MOC) $? -o $@
moc_editboard.cpp : $(top_srcdir)/include/gpsshogi/gui/editboard.h
	$(MOC) $? -o $@
	
# UIC
qmake_image_collection.cpp: $(images)
	$(UIC) -embed gpsshogigui $? -o $@

images = images/fu.png \
		images/ngin.png \
		images/rkaku.png \
		images/rryu.png \
		images/gin.png \
		images/nkei.png \
		images/rkei.png \
		images/rto.png \
		images/gyoku.png \
		images/nkyo.png \
		images/rkin.png \
		images/ruma.png \
		images/hi.png \
		images/o.png \
		images/rkyo.png \
		images/ryu.png \
		images/kaku.png \
		images/rfu.png \
		images/rngin.png \
		images/to.png \
		images/kei.png \
		images/rgin.png \
		images/rnkei.png \
		images/uma.png \
		images/kin.png \
		images/rgyoku.png \
		images/rnkyo.png \
		images/kyo.png \
		images/rhi.png \
		images/ro.png

EXTRA_DIST = images gui.pro

clean-local:
	-rm -f moc_board.cpp qmake_image_collection.cpp
