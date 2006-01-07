TEMPLATE = lib
CONFIG -= moc
CONFIG += thread debug warn
INCLUDEPATH += . ../../../osl/include ../../include
DEFINES += USE_GPL_POOL_ALLOCATOR
TARGET = gpsshogigui
include(../../qt-common-local.pro)
qt4 = $$find(QT_VERSION, "^4")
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
}
macx {
CONFIG += staticlib
DEFINES += __WORDSIZE=32
}
OSL_LIB *= lib
equals(OSL_LIB, lib) {
LIBS += -L../../../osl/lib -losl
} else {
LIBS += -L../../../osl/release -losl
}

# Input
HEADERS += ../../include/gpsshogi/gui/board.h ../../include/gpsshogi/gui/util.h
SOURCES += board.cc util.cc
