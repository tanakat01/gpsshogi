#include "mainwindow.h"
#include "openingEditor.h"

MainWindow::MainWindow(QWidget *parent, const char *name)
  : QMainWindow(parent, name)
{
  setCentralWidget(new OpeningEditor(this));
  resize(QSize(800, 600));
}
