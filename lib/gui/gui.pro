TEMPLATE = lib
CONFIG -= moc
CONFIG += thread
INCLUDEPATH += . ../../../osl/include ../../include
DEPENDPATH  += . ../../../osl/include ../../include
QT += qt3support
TARGET = gpsshogigui
include(../../qt-common.pro)
include(../../qt-common-local.pro)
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
QT3_ONLY_HEADERS = 
QT3_ONLY_SOURCES = 
}
macx {
CONFIG += staticlib
DEFINES += __WORDSIZE=32
}

# Input
HEADERS += ../../include/gpsshogi/gui/board.h ../../include/gpsshogi/gui/util.h ../../include/gpsshogi/gui/editboard.h\
 $$QT3_ONLY_HEADERS
SOURCES += board.cc util.cc editboard.cc\
 $$QT3_ONLY_SOURCES

