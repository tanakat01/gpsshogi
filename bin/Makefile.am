AM_CXXFLAGS = $(CUSTOM_FLAGS) -I$(top_srcdir)/include \
							-DOSL_HOME=\"$(pkgdatadir)\" -D_REENTRANT $(PTHREAD_CFLAGS)
AM_LDFLAGS  = $(PTHREAD_CFLAGS)
LDADD       = $(PTHREAD_LIBS) libperformancelog.la

# convenience library
noinst_LTLIBRARIES = libperformancelog.la
libperformancelog_la_SOURCES = htmlPerformanceLog.cc textPerformanceLog.cc htmlPerformanceLog.h textPerformanceLog.h 

bin_PROGRAMS = mtdfstat alphabetastat gpsshogi brinkmate

mtdfstat_SOURCES = mtdfstat.cc mtdfstat.h
alphabetastat_SOURCES = alphabetastat.cc
gpsshogi_SOURCES = gpsshogi.cc
brinkmate_SOURCES = brinkmate.cc

nobase_dist_pkglib_SCRIPTS = kif2csa.pl network.pl network_x1.pl \
network/chat_x1.pl \
network/scenario_x1.pl \
network/CsaClient.pm \
network/GpsShogi.pm \
scripts-for-game/auto_play.sh \
scripts-for-game/csacup.sh \
scripts-for-game/gps-network.sh \
scripts-for-game/gps-rs232c.sh \
scripts-for-game/gpwcup-network.sh \
scripts-for-game/gpwcup-rs232c.sh \
scripts-for-game/init_serial.sh \
scripts-for-game/p4.sh \
scripts-for-game/selfplay.sh \
scripts-for-game/wdoor-nagai.sh \
scripts-for-game/wdoor-yowai.sh \
scripts-for-game/wdoor.sh \
scripts-for-game/wdoor30.sh

