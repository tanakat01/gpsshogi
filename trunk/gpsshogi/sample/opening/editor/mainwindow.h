#ifndef _MAINWINDOW_H
#define _MAINWINDOW_H
#include <qmainwindow.h>

class OpeningEditor;
class MoveListView;
class MainWindow : public QMainWindow
{
public:
  MainWindow(QWidget *parent = 0, const char *name = 0);
private:
  OpeningEditor *editor;
};

#endif // _MAINWINDOW_H
