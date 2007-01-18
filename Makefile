GPSSHOGI_HOME = .
-include makefile.local
include $(GPSSHOGI_HOME)/makefile.conf

all:

viewer: gui-lib
	-rm sample/viewer/viewer
	cd sample/viewer; env $(QMAKEENV) $(QMAKEPATH)qmake $(QMAKEARG)
	cd sample/viewer; env $(QMAKEENV) $(MAKE) 

viewer-release: gui-lib
	-rm sample/viewer/viewer
	cd sample/viewer; env $(QMAKEENV) $(QMAKEPATH)qmake $(QMAKEARG) OSL_LIB=release
	cd sample/viewer; env $(QMAKEENV) $(MAKE)

gui-lib:
	-rm lib/gui/libgpsshogigui*
	cd lib/gui; env $(QMAKEENV) $(QMAKEPATH)qmake $(QMAKEARG)
	cd lib/gui; env $(QMAKEENV) $(MAKE)

clean:
	cd lib/gui; $(MAKE) clean
	cd sample/viewer; $(MAKE) clean
	cd bin; $(MAKE) clean
	cd lib; $(MAKE) clean
