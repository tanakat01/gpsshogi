#include <qpopupmenu.h>
#include <qmenubar.h>
#include <qaction.h>
#include <qapplication.h>

#include "mainwindow.h"
#include "openingEditor.h"

MainWindow::MainWindow(QWidget *parent, const char *name)
  : QMainWindow(parent, name)
{
  editor = new OpeningEditor(this);
  setCentralWidget(editor);
  resize(QSize(800, 600));

  QPopupMenu *fileMenu = new QPopupMenu(this);
  QAction *exitAction = new QAction("&Quit", QKeySequence("Ctrl+q"), this);
  connect(exitAction, SIGNAL(activated()), qApp, SLOT(quit()));
  exitAction->addTo(fileMenu);

  QPopupMenu *editMenu = new QPopupMenu(this);

  QAction *addAction = new QAction("&Add", 0, this);
  connect(addAction, SIGNAL(activated()), editor, SLOT(addMove()));
  addAction->addTo(editMenu);

  QAction *deleteAction = new QAction("&Delete", 0, this);
  connect(deleteAction, SIGNAL(activated()), editor, SLOT(deleteMove()));
  deleteAction->addTo(editMenu);

  editMenu->insertSeparator();

  QAction *clearAction = new QAction("&Clear Weight", 0, this);
  connect(clearAction, SIGNAL(activated()), editor, SLOT(clearWeight()));
  clearAction->addTo(editMenu);

  QAction *normalizeAction = new QAction("&Normalize Weight", 0, this);
  connect(normalizeAction, SIGNAL(activated()), editor, SLOT(normalizeWeight()));
  normalizeAction->addTo(editMenu);

  QPopupMenu *goMenu = new QPopupMenu(this);

  QAction *initialAction = new QAction("&Initial State", 0, this);
  connect(initialAction, SIGNAL(activated()), editor, SLOT(initialState()));
  initialAction->addTo(goMenu);

  QAction *forwardAction = new QAction("&Forward", 0, this);
  connect(forwardAction, SIGNAL(activated()), editor, SLOT(forward()));
  forwardAction->addTo(goMenu);

  QAction *backAction = new QAction("&Back", 0, this);
  connect(backAction, SIGNAL(activated()), editor, SLOT(back()));
  backAction->addTo(goMenu);

  menuBar()->insertItem("&File", fileMenu);
  menuBar()->insertItem("&Edit", editMenu);
  menuBar()->insertItem("&Go", goMenu);
}
