#ifndef _MAINWINDOW_H
#define _MAINWINDOW_H
#include <qmainwindow.h>

class Viewer;
class MoveListView;
class QLabel;
class CopyLabel;
#if QT_VERSION < 0x040000
#define Q3Action QAction
#endif
class Q3Action;
class QPixmap;
class MainWindow : public QMainWindow
{
Q_OBJECT
public:
  MainWindow(QWidget *parent = 0, const char *name = 0);
private slots:
  void updateStatusBar();
  void updateFlipButton(bool sente);
  void updateEffectButton(bool on);
private:
  QPixmap loadPixmap(const QString &name);
  Viewer *viewer;
  QLabel *moveLabel;
  QLabel *turnLabel;
  QLabel *evalLabel;
  QLabel *progressLabel;
  QLabel *threatmateLabel;
  Q3Action *flipAction;
  Q3Action *effectAction;
  CopyLabel *filenameLabel;
};

#endif // _MAINWINDOW_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
