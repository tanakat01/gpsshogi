TEMPLATE = lib
CONFIG -= moc
CONFIG += thread
CONFIG += staticlib
TARGET = gpsshogigui
include(../../qt-common-local.pro)
include(../../qt-common.pro)
INCLUDEPATH += . $$OSL_HOME_QT/include ../../include
DEPENDPATH  += . $$OSL_HOME_QT/include ../../include
QMAKE_LIBDIR += $$OSL_HOME_QT/lib 
LIBS += -losl_std
qt_version = $$[QT_VERSION]
qt4 = $$find(qt_version, "^4")

count (qt4, 1) {
  RESOURCES = gui.qrc
} else {
IMAGES = images/fu.png     images/ngin.png    images/rkaku.png  images/rryu.png \
	images/gin.png    images/nkei.png    images/rkei.png   images/rto.png \
	images/gyoku.png  images/nkyo.png    images/rkin.png   images/ruma.png \
	images/hi.png     images/o.png       images/rkyo.png   images/ryu.png \
	images/kaku.png   images/rfu.png     images/rngin.png  images/to.png \
	images/kei.png    images/rgin.png    images/rnkei.png  images/uma.png \
	images/kin.png    images/rgyoku.png  images/rnkyo.png \
	images/kyo.png    images/rhi.png     images/ro.png
QT3_ONLY_HEADERS = ../../include/gpsshogi/gui/editboard.h
QT3_ONLY_SOURCES = editboard.cc
}
macx {
DEFINES += __WORDSIZE=32
}

# Input
HEADERS += ../../include/gpsshogi/gui/board.h ../../include/gpsshogi/gui/util.h\
 ../../include/gpsshogi/gui/abstractBoard.h \
 ../../include/gpsshogi/gui/editBoard2.h \
 $$QT3_ONLY_HEADERS
SOURCES += board.cc util.cc abstractBoard.cc editBoard2.cc \
 $$QT3_ONLY_SOURCES

