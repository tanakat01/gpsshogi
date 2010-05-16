#include <qapplication.h>
#include "mainwindow.h"
#include <iostream>
#include <string>

namespace gpsshogi
{
  extern std::string gpsshogi_revision;
  extern std::string gpsshogi_copyright;
}

int main(int argc, char **argv)
{
  QApplication app(argc, argv);
#if QT_VERSION > 0x040000
  Q_INIT_RESOURCE(gui);
#endif
  QStringList opts = app.arguments();
  if (opts.contains("--version")) {
    std::cout << "viewer "  << gpsshogi::gpsshogi_revision << "\n\n"
       << gpsshogi::gpsshogi_copyright << "\n";
    return 0;
  } else if (opts.contains("--help")) {
    std::cout << 
      "USAGE: viewer [options]\n" <<
      " --version  show version\n" <<
      " --help     show this help message\n";
    return 0;
  }
  MainWindow mainWin;
  app.setMainWidget(&mainWin);
  mainWin.show();
  return app.exec();
}
