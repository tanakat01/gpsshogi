TEMPLATE = app
CONFIG += qt thread warn_on

include(../../qt-common-local.pro)
include(../../qt-common.pro)

INCLUDEPATH += . $$OSL_HOME_QT/include ../../include
DEPENDPATH  += . $$OSL_HOME_QT/osl/include ../../include
isEmpty(GPSSHOGIGUI) {
GPSSHOGIGUI = ../../lib/gui
}
macx {
  DEFINES += __WORDSIZE=32
} else {
  LIBS += -Wl,-rpath,`pwd`/$$GPSSHOGIGUI
}


LIBS += -L$$GPSSHOGIGUI -lgpsshogigui -lboost_thread$$BOOST_POSTFIX_MT

qt_version = $$[QT_VERSION]
qt4 = $$find(qt_version, "^4")
count (qt4, 1) {
  QT += qt3support xml network
  CONFIG += uic3
  RESOURCES = viewer.qrc
  # FIXME
  FORMS3 += searchdialog.ui quiescencesearchdialog.ui kisendialog.ui networkdialog.ui
  HEADERS += httpwindow.h
  SOURCES += httpwindow.cpp
  !isEmpty(NTESUKI) {
    FROMS3 += ntesukisearchdialog.ui
  }
} else {
  CONFIG += debug
  IMAGES += images/forward.png images/backward.png images/beginning.png \
          images/close.png images/end.png
  INTERFACES += searchdialog.ui quiescencesearchdialog.ui kisendialog.ui networkdialog.ui
#  Modules that are still not QT4 ready
QT3_ONLY_HEADERS = boardEditor.h

QT3_ONLY_SOURCES = boardEditor.cc
  !isEmpty(NTESUKI) {
    INTERFACES += ntesukisearchdialog.ui
  }
}

# Input
HEADERS += mainwindow.h viewer.h moveList.h analysisViewer.h checkmateViewer.h \
	tabchild.h kifuViewer.h boardTabChild.h \
	moveTree.h boardAndListTabChild.h searchdialogimpl.h piecePair.h \
	piecePairDialog.h moveGeneratorDialog.h quiescenceViewer.h \
	quiescenceTree.h problemAnalyzer.h copyLabel.h \
        kifuAnalyzer.h networkViewer.h dualEvaluationDialog.h \
        network/networkClient.h network/networkBoard.h\
        kifuFile.h \
        $$QT3_ONLY_HEADERS
SOURCES += main.cc mainwindow.cc viewer.cc moveList.cc analysisViewer.cc \
	checkmateViewer.cc kifuViewer.cc boardTabChild.cc \
	moveTree.cc boardAndListTabChild.cc searchdialogimpl.cc piecePair.cc \
	piecePairDialog.cc moveGeneratorDialog.cc quiescenceViewer.cc \
	quiescenceTree.cc problemAnalyzer.cc copyLabel.cc \
        kifuAnalyzer.cc networkViewer.cc dualEvaluationDialog.cc \
        network/networkClient.cc network/networkBoard.cc\
        kifuFile.cc \
        $$QT3_ONLY_SOURCES
!isEmpty(NTESUKI) {
  HEADERS += ntesukiViewer.h
  SOURCES += ntesukiViewer.cc
  DEFINES += ENABLE_NTESUKI
}
