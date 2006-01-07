TEMPLATE = app
CONFIG += qt thread warn_on debug
INCLUDEPATH += . ../../../osl/include ../../include
macx {
  DEFINES += __WORDSIZE=32
} else {
  LIBS += -Wl,-rpath,`pwd`/../../lib/gui
}
LIBS += -L../../lib/gui -lgpsshogigui

include(../../qt-common-local.pro)

OSL_LIB *= lib
equals(OSL_LIB, lib) {
LIBS += -L../../../osl/lib -losl
} else {
LIBS += -L../../../osl/release -losl
}
OSL_MALLOC *= pool
equals(OSL_MALLOC, pool) {
DEFINES += USE_GPL_POOL_ALLOCATOR
} else { 
LIBS += -L../../../osl/lib/third_party/tcmalloc -ltcmalloc
}

qt4 = $$find(QT_VERSION, "^4")
count (qt4, 1) {
  QT += qt3support xml
  CONFIG += uic3
  RESOURCES = viewer.qrc
  FORMS3 += searchdialog.ui quiescencesearchdialog.ui kisendialog.ui networkdialog.ui \
        ntesukisearchdialog.ui
} else {
  IMAGES += images/forward.png images/backward.png images/beginning.png \
          images/close.png images/end.png
  INTERFACES += searchdialog.ui quiescencesearchdialog.ui kisendialog.ui networkdialog.ui ntesukisearchdialog.ui
}

# Input
HEADERS += mainwindow.h viewer.h moveList.h analysisViewer.h checkmateViewer.h \
	tabchild.h kifuViewer.h boardTabChild.h \
	moveTree.h boardAndListTabChild.h searchdialogimpl.h piecePair.h \
	piecePairDialog.h moveGeneratorDialog.h quiescenceViewer.h \
	quiescenceTree.h problemAnalyzer.h copyLabel.h ntesukiViewer.h \
        kifuAnalyzer.h networkViewer.h \
        network/networkClient.h network/networkBoard.h
SOURCES += main.cc mainwindow.cc viewer.cc moveList.cc analysisViewer.cc \
	checkmateViewer.cc kifuViewer.cc boardTabChild.cc \
	moveTree.cc boardAndListTabChild.cc searchdialogimpl.cc piecePair.cc \
	piecePairDialog.cc moveGeneratorDialog.cc quiescenceViewer.cc \
	quiescenceTree.cc problemAnalyzer.cc copyLabel.cc ntesukiViewer.cc \
        kifuAnalyzer.cc networkViewer.cc \
        network/networkClient.cc network/networkBoard.cc
