#include "mainwindow.h"

#include <qpopupmenu.h>
#include <qmenubar.h>
#include <qaction.h>
#include <qapplication.h>
#include <qlabel.h>
#include <qstatusbar.h>

#include "viewer.h"
#include "copyLabel.h"

MainWindow::MainWindow(QWidget *parent, const char *name)
  : QMainWindow(parent, name)
{
  viewer = new Viewer(this);
  setCentralWidget(viewer);
  resize(QSize(1000, 600));
  for (int i = 0; i < qApp->argc(); i++)
  {
    if (strcmp("-csa", qApp->argv()[i]) == 0)
    {
      if (i + 1 < qApp->argc() && qApp->argv()[i + 1][0] != '-')
      {
	std::string fileName(qApp->argv()[i + 1]);
	viewer->open(fileName);
      }
      if (i + 2 < qApp->argc() && qApp->argv()[i + 2][0] != '-')
      {
	bool ok;
	int index = QString(qApp->argv()[i + 2]).toInt(&ok);
	if (ok)
	  viewer->moveTo(index - 1);
      }
    }
    else if (strcmp("-kisen", qApp->argv()[i]) == 0)
    {
      if (i + 2 < qApp->argc() && qApp->argv()[i + 2][0] != '-')
      {
	std::string fileName(qApp->argv()[i + 1]);
	bool ok;
	int index = QString(qApp->argv()[i + 2]).toInt(&ok);
	if (ok)
	  viewer->open(fileName, index);
      }
    }
  }

  QPopupMenu *fileMenu = new QPopupMenu(this);

  QAction *openAction = new QAction("&Open", QKeySequence("Ctrl+o"), this);
  connect(openAction, SIGNAL(activated()), viewer, SLOT(open()));
  openAction->addTo(fileMenu);

  QAction *nextAction = new QAction("Open &Next", 0, this);
  connect(nextAction, SIGNAL(activated()), viewer, SLOT(nextFile()));
  nextAction->addTo(fileMenu);

  QAction *prevAction = new QAction("Open &Previous", 0, this);
  connect(prevAction, SIGNAL(activated()), viewer, SLOT(prevFile()));
  prevAction->addTo(fileMenu);

  QAction *hirateAction = new QAction("&Hirate", 0, this);
  connect(hirateAction, SIGNAL(activated()), viewer, SLOT(hirate()));
  hirateAction->addTo(fileMenu);

  QAction *networkAction = new QAction("Open Network &Connection", 0, this);
  connect(networkAction, SIGNAL(activated()), viewer, SLOT(network()));
  networkAction->addTo(fileMenu);

  QAction *viewAction = new QAction("&View", 0, this);
  connect(viewAction, SIGNAL(activated()), viewer, SLOT(view()));
  viewAction->addTo(fileMenu);

  QAction *viewInNewTabAction = new QAction("View In New &Tab", 0, this);
  connect(viewInNewTabAction, SIGNAL(activated()), viewer, SLOT(viewInNewTab()));
  viewInNewTabAction->addTo(fileMenu);

  QAction *watchFileAction = new QAction("&Watch File", 0, this);
  watchFileAction->setToggleAction(true);
  connect(watchFileAction, SIGNAL(toggled(bool)), viewer, SLOT(watchFile(bool)));
  watchFileAction->addTo(fileMenu);

  QAction *saveToAction = new QAction("Save &Moves To Now", 0, this);
  connect(saveToAction, SIGNAL(activated()), viewer, SLOT(saveMovesToCurrent()));
  saveToAction->addTo(fileMenu);

  QAction *exportAction = new QAction("&Export", 0, this);
  connect(exportAction, SIGNAL(activated()), viewer, SLOT(exportCurrent()));
  exportAction->addTo(fileMenu);

  QAction *exitAction = new QAction("&Quit", QKeySequence("Ctrl+q"), this);
  connect(exitAction, SIGNAL(activated()), qApp, SLOT(quit()));
  exitAction->addTo(fileMenu);

  QPopupMenu *editMenu = new QPopupMenu(this);

  QAction *copyAction = new QAction("&Copy", QKeySequence("Ctrl+c"), this);
  connect(copyAction, SIGNAL(activated()), viewer, SLOT(copy()));
  copyAction->addTo(editMenu);

  QAction *copyBoardAndMovesAction = new QAction("Copy &Board and Moves",
						 0, this);
  connect(copyBoardAndMovesAction, SIGNAL(activated()),
	  viewer, SLOT(copyBoardAndMoves()));
  copyBoardAndMovesAction->addTo(editMenu);

  QPopupMenu *goMenu = new QPopupMenu(this);

  QAction *initialAction = new QAction("&Initial State", 0, this);
  connect(initialAction, SIGNAL(activated()), viewer, SLOT(toInitialState()));
  initialAction->setIconSet(QPixmap::fromMimeSource("beginning.png"));
  initialAction->addTo(goMenu);

  QAction *forwardAction = new QAction("&Forward", QKeySequence("Ctrl+f"), this);
  forwardAction->setIconSet(QPixmap::fromMimeSource("forward.png"));
  connect(forwardAction, SIGNAL(activated()), viewer, SLOT(forward()));
  forwardAction->addTo(goMenu);

  QAction *backAction = new QAction("&Backward", QKeySequence("Ctrl+b"), this);
  backAction->setIconSet(QPixmap::fromMimeSource("backward.png"));
  connect(backAction, SIGNAL(activated()), viewer, SLOT(backward()));
  backAction->addTo(goMenu);

  QAction *lastAction = new QAction("&Last", 0, this);
  lastAction->setIconSet(QPixmap::fromMimeSource("end.png"));
  connect(lastAction, SIGNAL(activated()), viewer, SLOT(toLastState()));
  lastAction->addTo(goMenu);

  QPopupMenu *analysisMenu = new QPopupMenu(this);

  QAction *analyzeAction = new QAction("&Analyze", 0, this);
  connect(analyzeAction, SIGNAL(activated()), viewer, SLOT(analyze()));
  analyzeAction->addTo(analysisMenu);

  QAction *analyzeInNewTabAction = new QAction("Analyze In New &Tab", 0, this);
  connect(analyzeInNewTabAction, SIGNAL(activated()), viewer,
	  SLOT(analyzeInNewTab()));
  analyzeInNewTabAction->addTo(analysisMenu);

  QAction *analyzeProblemsAction = new QAction("Analy&ze Problems", 0, this);
  connect(analyzeProblemsAction, SIGNAL(activated()), viewer, SLOT(analyzeProblems()));
  analyzeProblemsAction->addTo(analysisMenu);

  QAction *checkmateAction = new QAction("&Checkmate Search", 0, this);
  connect(checkmateAction, SIGNAL(activated()), viewer, SLOT(checkmateSearch()));
  checkmateAction->addTo(analysisMenu);

  QAction *altCheckmateAction = new QAction("C&heckmate Search (alt)", 0, this);
  connect(altCheckmateAction, SIGNAL(activated()), viewer, SLOT(altCheckmateSearch()));
  altCheckmateAction->addTo(analysisMenu);

  QAction *simulationAction = new QAction("&Simulation Search", 0, this);
  connect(simulationAction, SIGNAL(activated()), viewer, SLOT(checkmateSimulation()));
  simulationAction->addTo(analysisMenu);

  QAction *ntesukiAction = new QAction("&Ntesuki Search", 0, this);
  connect(ntesukiAction, SIGNAL(activated()), viewer, SLOT(ntesukiSearch()));
  ntesukiAction->addTo(analysisMenu);

  QAction *quiescenceAction = new QAction("&Quiescence Search", 0, this);
  connect(quiescenceAction, SIGNAL(activated()), viewer, SLOT(quiescenceSearch()));
  quiescenceAction->addTo(analysisMenu);

  QAction *quiescenceHalfAction = new QAction("Q&uiescence Search Half Depth", 0, this);
  connect(quiescenceHalfAction, SIGNAL(activated()), viewer, SLOT(quiescenceSearchHalf()));
  quiescenceHalfAction->addTo(analysisMenu);

  QAction *piecePairAction = new QAction("Show &PiecePair Dialog", 0, this);
  connect(piecePairAction, SIGNAL(activated()), viewer, SLOT(piecePairDialog()));
  piecePairAction->addTo(analysisMenu);

  QAction *moveGenerateAction = new QAction("Show Generated &Moves Dialog", 0, this);
  connect(moveGenerateAction, SIGNAL(activated()), viewer, SLOT(moveGenerateDialog()));
  moveGenerateAction->addTo(analysisMenu);

  QAction *kifuAnalyzeAction = new QAction("Analyze &Kifu", 0, this);
  connect(kifuAnalyzeAction, SIGNAL(activated()), viewer, SLOT(kifuAnalyze()));
  kifuAnalyzeAction->addTo(analysisMenu);

  QPopupMenu *viewMenu = new QPopupMenu(this);

  flipAction = new QAction("&Flip View", 0, this);
  connect(flipAction, SIGNAL(toggled(bool)), viewer,
	  SLOT(setOrientation(bool)));
  flipAction->setToggleAction(true);
  flipAction->addTo(viewMenu);
  effectAction = new QAction("Show &Effect", 0, this);
  connect(effectAction, SIGNAL(toggled(bool)), viewer,
	  SLOT(enableEffect(bool)));
  effectAction->setToggleAction(true);
  effectAction->addTo(viewMenu);

  menuBar()->insertItem("&File", fileMenu);
  menuBar()->insertItem("&Edit", editMenu);
  menuBar()->insertItem("&Go", goMenu);
  menuBar()->insertItem("&Analysis", analysisMenu);
  menuBar()->insertItem("&View", viewMenu);

  QToolBar *toolbar = new QToolBar("Go", this);
  initialAction->addTo(toolbar);
  backAction->addTo(toolbar);
  forwardAction->addTo(toolbar);
  lastAction->addTo(toolbar);

  moveLabel = new QLabel(QString::fromUtf8(" 1234手 "), this);
  moveLabel->setAlignment(AlignHCenter);
  moveLabel->setMinimumSize(moveLabel->sizeHint());
  statusBar()->addWidget(moveLabel);

  turnLabel = new QLabel(QString::fromUtf8(" 先手 "), this);
  turnLabel->setAlignment(AlignHCenter);
  turnLabel->setMinimumSize(turnLabel->sizeHint());
  statusBar()->addWidget(turnLabel);

  evalLabel = new QLabel(QString::fromUtf8("評価値: 1234567890"),
			 this);
  evalLabel->setAlignment(AlignHCenter);
  evalLabel->setMinimumSize(evalLabel->sizeHint());
  statusBar()->addWidget(evalLabel);

  progressLabel = new QLabel(QString::fromUtf8("進行度: 12"),
			     this);
  progressLabel->setAlignment(AlignHCenter);
  progressLabel->setMinimumSize(progressLabel->sizeHint());
  statusBar()->addWidget(progressLabel);

  threatmateLabel = new QLabel(QString::fromUtf8("詰めろ確率: 1234"),
			       this);
  threatmateLabel->setAlignment(AlignHCenter);
  threatmateLabel->setMinimumSize(threatmateLabel->sizeHint());
  statusBar()->addWidget(threatmateLabel);

  filenameLabel = new CopyLabel(QString::fromUtf8("12345678901234567890"),
				this);
  filenameLabel->setAlignment(AlignHCenter);
  filenameLabel->setMinimumSize(filenameLabel->sizeHint());
  statusBar()->addWidget(filenameLabel);

  connect(viewer, SIGNAL(statusChanged()),
	  this, SLOT(updateStatusBar()));
  connect(viewer, SIGNAL(orientationChanged(bool)),
	  this, SLOT(updateFlipButton(bool)));
  connect(viewer, SIGNAL(effectChanged(bool)),
	  this, SLOT(updateEffectButton(bool)));
  updateStatusBar();
}

void MainWindow::updateStatusBar()
{
  moveLabel->setText(QString::fromUtf8(" %1手 ").arg(viewer->moveCount()));
  if (viewer->turn() == osl::BLACK)
    turnLabel->setText(QString::fromUtf8("先手"));
  else
    turnLabel->setText(QString::fromUtf8("後手"));

  evalLabel->setText(QString::fromUtf8("評価値: %1").arg(viewer->evalState()));
  osl::stl::vector<int> progress;
  viewer->progressOfState(progress);
  progressLabel->setText(QString::fromUtf8("進行度: %1 %2 %3").arg(progress[0]).arg(progress[1]).arg(progress[2]));
  threatmateLabel->setText(QString::fromUtf8("詰めろ確率: %1").arg(viewer->checkmateProbability()));
  filenameLabel->setText(viewer->getFilename());
}

void MainWindow::updateFlipButton(bool sente)
{
  flipAction->setOn(!sente);
}

void MainWindow::updateEffectButton(bool on)
{
  effectAction->setOn(on);
}
