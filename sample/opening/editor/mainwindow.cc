#include "mainwindow.h"

#include <qpopupmenu.h>
#include <qmenubar.h>
#include <qaction.h>
#include <qapplication.h>
#include <qlabel.h>
#include <qstatusbar.h>

#include "openingEditor.h"

MainWindow::MainWindow(QWidget *parent, const char *name)
  : QMainWindow(parent, name)
{
  std::string fileName("opening");
  char *csaFile = NULL;
  for (int i = 0; i < qApp->argc(); i++)
  {
    if (strcmp("-file", qApp->argv()[i]) == 0)
    {
      if (i + 1 < qApp->argc() && qApp->argv()[i + 1][0] != '-')
	fileName = std::string(qApp->argv()[i + 1]);
    }
    if (strcmp("-csa", qApp->argv()[i]) == 0)
    {
      if (i + 1 < qApp->argc() && qApp->argv()[i + 1][0] != '-')
	csaFile = qApp->argv()[i + 1];
    }
  }
  editor = new OpeningEditor(fileName, csaFile, this);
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

  QAction *forwardAction = new QAction("&Forward", QKeySequence("Ctrl+f"), this);
  connect(forwardAction, SIGNAL(activated()), editor, SLOT(forward()));
  forwardAction->addTo(goMenu);

  QAction *backAction = new QAction("&Back", QKeySequence("Ctrl+b"), this);
  connect(backAction, SIGNAL(activated()), editor, SLOT(back()));
  backAction->addTo(goMenu);

  menuBar()->insertItem("&File", fileMenu);
  menuBar()->insertItem("&Edit", editMenu);
  menuBar()->insertItem("&Go", goMenu);

  moveLabel = new QLabel(QString::fromUtf8(" 1234手 "), this);
  moveLabel->setAlignment(AlignHCenter);
  moveLabel->setMinimumSize(moveLabel->sizeHint());
  statusBar()->addWidget(moveLabel);

  turnLabel = new QLabel(QString::fromUtf8(" 先手 "), this);
  turnLabel->setAlignment(AlignHCenter);
  turnLabel->setMinimumSize(turnLabel->sizeHint());
  statusBar()->addWidget(turnLabel);

  winCountLabel = new QLabel(QString::fromUtf8(" 先手: 1234567890 後手 1234567890 "),
			 this);
  winCountLabel->setAlignment(AlignHCenter);
  winCountLabel->setMinimumSize(winCountLabel->sizeHint());
  statusBar()->addWidget(winCountLabel);

  connect(editor, SIGNAL(statusChanged()),
	  this, SLOT(updateStatusBar()));

  updateStatusBar();
}

void MainWindow::updateStatusBar()
{
  moveLabel->setText(QString::fromUtf8(" %1手 ").arg(editor->moveCount()));
  if (editor->turn() == osl::BLACK)
    turnLabel->setText(QString::fromUtf8("先手"));
  else
    turnLabel->setText(QString::fromUtf8("後手"));

  winCountLabel->setText(QString::fromUtf8("先手: %1 後手: %2").
			 arg(editor->blackWinCount()).
			 arg(editor->whiteWinCount()));
}

