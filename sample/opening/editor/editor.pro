TEMPLATE = app
CONFIG += qt warn_on thread debug
INCLUDEPATH += . ../../../../osl/include ../../../include
DEPENDPATH += . ../../../../osl/include ../../../include
isEmpty(GPSSHOGIGUI) {
GPSSHOGIGUI = ../../../lib/gui
}
macx {
  DEFINES += __WORDSIZE=32
} else {
  # FIXME
  LIBS -= -L../../../osl/lib -losl
  LIBS += -Wl,-rpath,`pwd`/$$GPSSHOGIGUI -L../../../../osl/lib -losl -lboost_filesystem
}
LIBS += -L$$GPSSHOGIGUI -lgpsshogigui -lboost_thread -lqdbm

include(../../qt-common.pro)
include(../../qt-common-local.pro)

# Input
HEADERS += mainwindow.h movelist.h openingEditor.h ../editor.h moveHist.h
SOURCES += main.cc mainwindow.cc movelist.cc openingEditor.cc ../editor.cc moveHist.cc
