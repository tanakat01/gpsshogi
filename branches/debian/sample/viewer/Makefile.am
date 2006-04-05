AM_CXXFLAGS = $(CUSTOM_FLAGS) \
							-I$(top_srcdir)/include -DOSL_HOME=\"$(pkgdatadir)\" \
							-D_REENTRANT $(PTHREAD_CFLAGS) \
							-DQT_THREAD_SUPPORT -DQT_SHARED -DQT_TABLET_SUPPORT
# -DQT_DEBUG
AM_LDFLAGS  = -L/usr/share/qt3/lib $(PTHREAD_CFLAGS)

INCPATH  = -I/usr/include/qt3
#INCPATH  = -I/usr/share/qt3/mkspecs/default -I/usr/include/qt3

QT3_ONLY_HEADERS_TODO = boardEditor.h
QT3_ONLY_SOURCES_TODO = boardEditor.cc
QT3_ONLY_MOC_TODO     = moc_boardEditor.cc

viewer_headers = mainwindow.h viewer.h moveList.h analysisViewer.h checkmateViewer.h \
	tabchild.h kifuViewer.h boardTabChild.h \
	moveTree.h boardAndListTabChild.h searchdialogimpl.h piecePair.h \
	piecePairDialog.h moveGeneratorDialog.h quiescenceViewer.h \
	quiescenceTree.h problemAnalyzer.h copyLabel.h ntesukiViewer.h \
        kifuAnalyzer.h networkViewer.h \
        network/networkClient.h network/networkBoard.h \
        $(QT3_ONLY_HEADERS_TODO)
				
viewer_sources = main.cc mainwindow.cc viewer.cc moveList.cc analysisViewer.cc \
	checkmateViewer.cc kifuViewer.cc boardTabChild.cc \
	moveTree.cc boardAndListTabChild.cc searchdialogimpl.cc piecePair.cc \
	piecePairDialog.cc moveGeneratorDialog.cc quiescenceViewer.cc \
	quiescenceTree.cc problemAnalyzer.cc copyLabel.cc ntesukiViewer.cc \
        kifuAnalyzer.cc networkViewer.cc \
        network/networkClient.cc network/networkBoard.cc \
        $(QT3_ONLY_SOURCES_TODO)

moc_sources = moc_mainwindow.cc \
		moc_viewer.cc \
		moc_moveList.cc \
		moc_analysisViewer.cc \
		moc_kifuViewer.cc \
		moc_boardTabChild.cc \
		moc_moveTree.cc \
		moc_boardAndListTabChild.cc \
		moc_searchdialogimpl.cc \
		moc_piecePair.cc \
		moc_moveGeneratorDialog.cc \
		moc_quiescenceTree.cc \
		moc_problemAnalyzer.cc \
		moc_copyLabel.cc \
		moc_ntesukiViewer.cc \
		moc_networkViewer.cc \
		moc_searchdialog.cc \
		moc_quiescencesearchdialog.cc \
		moc_kisendialog.cc \
		moc_networkdialog.cc \
		moc_ntesukisearchdialog.cc \
		$(QT3_ONLY_MOC_TODO)
    

interfaces = searchdialog.ui quiescencesearchdialog.ui kisendialog.ui networkdialog.ui \
						 ntesukisearchdialog.ui
interfaces_sources = $(interfaces:.ui=.cc)
interfaces_headers = $(interfaces:.ui=.h)

bin_PROGRAMS = gpsshogiviewer
gpsshogiviewer_CXXFLAGS = $(INCPATH) $(AM_CXXFLAGS)
gpsshogiviewer_LDADD    = $(PTHREAD_LIBS)  \
												  $(top_builddir)/lib/gui/libgpsshogigui.la
gpsshogiviewer_SOURCES  = $(interfaces_headers) $(interfaces_sources) \
													$(moc_sources) network/moc_networkClient.cc \
													$(viewer_headers) $(viewer_sources) \
                          qmake_image_collection.cc
														

# MOC
$(moc_sources) : moc_%.cc : %.h
	$(MOC) $< -o $@
	
network/moc_networkClient.cc : network/networkClient.h
	$(MOC) $< -o $@

# UIC
$(interfaces_headers) : %.h : %.ui
	$(UIC) $< -o $@
$(interfaces_sources) : %.cc : %.h
	$(UIC) $*.ui -i $< -o $@

qmake_image_collection.cc : $(images)
	$(UIC) -embed gpsshogiviewer $? -o $@

images = images/forward.png images/backward.png images/beginning.png \
	images/close.png images/end.png images/icon-chat.png images/icon.png

EXTRA_DIST = images viewr.pro

clean-local :
	-rm -f $(moc_sources) network/moc_networkClient.cc 
	-rm -f $(interfaces:.ui=.h)
	-rm -f $(interfaces:.ui=.cc)
	-rm -f qmake_image_collection.cc


