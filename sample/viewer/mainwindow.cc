#include "mainwindow.h"

#if QT_VERSION >= 0x040000
#include <Q3PopupMenu>
#include <Q3Action>
#include <QToolBar>
#else
#include <qpopupmenu.h>
#include <qaction.h>
#define Q3PopupMenu QPopupMenu
#endif
#include <qmenubar.h>
#include <qapplication.h>
#include <qlabel.h>
#include <qstatusbar.h>
#include <qtooltip.h>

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

  Q3PopupMenu *fileMenu = new Q3PopupMenu(this);

  Q3Action *openAction = new Q3Action("&Open", QKeySequence("Ctrl+o"), this);
  connect(openAction, SIGNAL(activated()), viewer, SLOT(open()));
  openAction->addTo(fileMenu);

  Q3Action *nextAction = new Q3Action("Open &Next", 0, this);
  connect(nextAction, SIGNAL(activated()), viewer, SLOT(nextFile()));
  nextAction->addTo(fileMenu);

  Q3Action *prevAction = new Q3Action("Open &Previous", 0, this);
  connect(prevAction, SIGNAL(activated()), viewer, SLOT(prevFile()));
  prevAction->addTo(fileMenu);

  Q3Action *urlAction = new Q3Action("Open &Url", QKeySequence("Ctrl+u"), this);
  connect(urlAction, SIGNAL(activated()), viewer, SLOT(openUrl()));
  urlAction->addTo(fileMenu);

  Q3Action *hirateAction = new Q3Action("&Hirate", 0, this);
  connect(hirateAction, SIGNAL(activated()), viewer, SLOT(hirate()));
  hirateAction->addTo(fileMenu);

  Q3Action *networkAction = new Q3Action("Open Network &Connection", 0, this);
  connect(networkAction, SIGNAL(activated()), viewer, SLOT(network()));
  networkAction->addTo(fileMenu);

  Q3Action *viewAction = new Q3Action("&View", 0, this);
  connect(viewAction, SIGNAL(activated()), viewer, SLOT(view()));
  viewAction->addTo(fileMenu);

  Q3Action *viewInNewTabAction = new Q3Action("View In New &Tab", 0, this);
  connect(viewInNewTabAction, SIGNAL(activated()), viewer, SLOT(viewInNewTab()));
  viewInNewTabAction->addTo(fileMenu);

  Q3Action *watchFileAction = new Q3Action("&Watch File", 0, this);
  watchFileAction->setToggleAction(true);
  connect(watchFileAction, SIGNAL(toggled(bool)), viewer, SLOT(watchFile(bool)));
  watchFileAction->addTo(fileMenu);

  Q3Action *saveToAction = new Q3Action("Save &Moves To Now", 0, this);
  connect(saveToAction, SIGNAL(activated()), viewer, SLOT(saveMovesToCurrent()));
  saveToAction->addTo(fileMenu);

  Q3Action *exportAction = new Q3Action("&Export", 0, this);
  connect(exportAction, SIGNAL(activated()), viewer, SLOT(exportCurrent()));
  exportAction->addTo(fileMenu);

  Q3Action *exitAction = new Q3Action("&Quit", QKeySequence("Ctrl+q"), this);
  connect(exitAction, SIGNAL(activated()), qApp, SLOT(quit()));
  exitAction->addTo(fileMenu);

  Q3PopupMenu *editMenu = new Q3PopupMenu(this);

  Q3Action *copyAction = new Q3Action("&Copy", QKeySequence("Ctrl+c"), this);
  connect(copyAction, SIGNAL(activated()), viewer, SLOT(copy()));
  copyAction->addTo(editMenu);

  Q3Action *copyBoardAndMovesAction = new Q3Action("Copy &Board and Moves",
						 0, this);
  connect(copyBoardAndMovesAction, SIGNAL(activated()),
	  viewer, SLOT(copyBoardAndMoves()));
  copyBoardAndMovesAction->addTo(editMenu);

  Q3Action *editStateAction = new Q3Action("Edit B&oard",
					   0, this);
  connect(editStateAction, SIGNAL(activated()),
	  viewer, SLOT(editState()));
  editStateAction->addTo(editMenu);

  Q3PopupMenu *goMenu = new Q3PopupMenu(this);

  Q3Action *initialAction = new Q3Action("&Initial State", 0, this);
  connect(initialAction, SIGNAL(activated()), viewer, SLOT(toInitialState()));
  initialAction->setIconSet(loadPixmap("beginning.png"));
  initialAction->addTo(goMenu);

  Q3Action *forwardAction = new Q3Action("&Forward", QKeySequence("Ctrl+f"), this);
  forwardAction->setIconSet(loadPixmap("forward.png"));
  connect(forwardAction, SIGNAL(activated()), viewer, SLOT(forward()));
  forwardAction->addTo(goMenu);

  Q3Action *backAction = new Q3Action("&Backward", QKeySequence("Ctrl+b"), this);
  backAction->setIconSet(loadPixmap("backward.png"));
  connect(backAction, SIGNAL(activated()), viewer, SLOT(backward()));
  backAction->addTo(goMenu);

  Q3Action *lastAction = new Q3Action("&Last", 0, this);
  lastAction->setIconSet(loadPixmap("end.png"));
  connect(lastAction, SIGNAL(activated()), viewer, SLOT(toLastState()));
  lastAction->addTo(goMenu);

  Q3PopupMenu *analysisMenu = new Q3PopupMenu(this);

  Q3Action *analyzeAction = new Q3Action("&Analyze", 0, this);
  connect(analyzeAction, SIGNAL(activated()), viewer, SLOT(analyze()));
  analyzeAction->addTo(analysisMenu);

  Q3Action *analyzeInNewTabAction = new Q3Action("Analyze In New &Tab", 0, this);
  connect(analyzeInNewTabAction, SIGNAL(activated()), viewer,
	  SLOT(analyzeInNewTab()));
  analyzeInNewTabAction->addTo(analysisMenu);

  Q3Action *analyzeProblemsAction = new Q3Action("Analy&ze Problems", 0, this);
  connect(analyzeProblemsAction, SIGNAL(activated()), viewer, SLOT(analyzeProblems()));
  analyzeProblemsAction->addTo(analysisMenu);

  Q3Action *checkmateAction = new Q3Action("&Checkmate Search", 0, this);
  connect(checkmateAction, SIGNAL(activated()), viewer, SLOT(checkmateSearch()));
  checkmateAction->addTo(analysisMenu);

  Q3Action *altCheckmateAction = new Q3Action("C&heckmate Search (alt)", 0, this);
  connect(altCheckmateAction, SIGNAL(activated()), viewer, SLOT(altCheckmateSearch()));
  altCheckmateAction->addTo(analysisMenu);

  Q3Action *simulationAction = new Q3Action("&Simulation Search", 0, this);
  connect(simulationAction, SIGNAL(activated()), viewer, SLOT(checkmateSimulation()));
  simulationAction->addTo(analysisMenu);

#ifdef ENABLE_NTESUKI
  Q3Action *ntesukiAction = new Q3Action("&Ntesuki Search", 0, this);
  connect(ntesukiAction, SIGNAL(activated()), viewer, SLOT(ntesukiSearch()));
  ntesukiAction->addTo(analysisMenu);
#endif

  Q3Action *quiescenceAction = new Q3Action("&Quiescence Search", 0, this);
  connect(quiescenceAction, SIGNAL(activated()), viewer, SLOT(quiescenceSearch()));
  quiescenceAction->addTo(analysisMenu);

  Q3Action *quiescenceHalfAction = new Q3Action("Q&uiescence Search Half Depth", 0, this);
  connect(quiescenceHalfAction, SIGNAL(activated()), viewer, SLOT(quiescenceSearchHalf()));
  quiescenceHalfAction->addTo(analysisMenu);

  Q3Action *piecePairAction = new Q3Action("Show &PiecePair Dialog", 0, this);
  connect(piecePairAction, SIGNAL(activated()), viewer, SLOT(piecePairDialog()));
  piecePairAction->addTo(analysisMenu);

  Q3Action *moveGenerateAction = new Q3Action("Show Generated &Moves Dialog", 0, this);
  connect(moveGenerateAction, SIGNAL(activated()), viewer, SLOT(moveGenerateDialog()));
  moveGenerateAction->addTo(analysisMenu);
  Q3Action *new_generation_action = new Q3Action("&New MoveGenerator", 0, this);
  connect(new_generation_action, SIGNAL(toggled(bool)), viewer,
	  SLOT(enableNewGeneration(bool)));
  new_generation_action->setToggleAction(true);
  new_generation_action->addTo(analysisMenu);
  new_generation_action->setOn(true);

  Q3Action *kifuAnalyzeAction = new Q3Action("Analyze &Kifu", 0, this);
  connect(kifuAnalyzeAction, SIGNAL(activated()), viewer, SLOT(kifuAnalyze()));
  kifuAnalyzeAction->addTo(analysisMenu);

  Q3PopupMenu *viewMenu = new Q3PopupMenu(this);

  flipAction = new Q3Action("&Flip View", 0, this);
  connect(flipAction, SIGNAL(toggled(bool)), viewer,
	  SLOT(setOrientation(bool)));
  flipAction->setToggleAction(true);
  flipAction->addTo(viewMenu);
  effectAction = new Q3Action("Show &Effect", 0, this);
  connect(effectAction, SIGNAL(toggled(bool)), viewer,
	  SLOT(enableEffect(bool)));
  effectAction->setToggleAction(true);
  effectAction->addTo(viewMenu);
  Q3Action *evalGraphAction = new Q3Action("Evaluation Graph", 0, this);
  evalGraphAction->addTo(viewMenu);
  connect(evalGraphAction, SIGNAL(activated()), viewer, SLOT(openEvalGraph()));  
  menuBar()->insertItem("&File", fileMenu);
  menuBar()->insertItem("&Edit", editMenu);
  menuBar()->insertItem("&Go", goMenu);
  menuBar()->insertItem("&Analysis", analysisMenu);
  menuBar()->insertItem("&View", viewMenu);

#if QT_VERSION >= 0x040000
  QToolBar *toolbar = addToolBar("Go");
  toolbar->addAction(loadPixmap("beginning.png"),
		     "&Initial State",
		     viewer, SLOT(toInitialState()));
  toolbar->addAction(loadPixmap("backward.png"),
		     "&Backward",
		     viewer, SLOT(backward()));
  toolbar->addAction(loadPixmap("forward.png"),
		     "&Forward",
		     viewer, SLOT(forward()));
  toolbar->addAction(loadPixmap("end.png"),
		     "&Last",
		     viewer, SLOT(toLastState()));
#else
  QToolBar *toolbar = new QToolBar("Go", this);
  initialAction->addTo(toolbar);
  backAction->addTo(toolbar);
  forwardAction->addTo(toolbar);
  lastAction->addTo(toolbar);
#endif

  moveLabel = new QLabel(QString::fromUtf8(" 1234手 "), statusBar());
  moveLabel->setAlignment(Qt::AlignHCenter);
  moveLabel->setMinimumSize(moveLabel->sizeHint());
  statusBar()->addWidget(moveLabel);

  turnLabel = new QLabel(QString::fromUtf8(" 先手 "), statusBar());
  turnLabel->setAlignment(Qt::AlignHCenter);
  turnLabel->setMinimumSize(turnLabel->sizeHint());
  statusBar()->addWidget(turnLabel);

  evalLabel = new QLabel(QString::fromUtf8("評価値: 1234567890"),
			 statusBar());
#if QT_VERSION >= 0x040000
  evalLabel->setToolTip(QString::fromUtf8("評価値: 合計 (序盤 終盤"
					  " 危険 安全 駒補正)"));
#endif
  evalLabel->setAlignment(Qt::AlignHCenter);
  evalLabel->setMinimumSize(evalLabel->sizeHint());
  statusBar()->addWidget(evalLabel);

  progressLabel = new QLabel(QString::fromUtf8("進行度: 12"),
			     statusBar());
  progressLabel->setAlignment(Qt::AlignHCenter);
  progressLabel->setMinimumSize(progressLabel->sizeHint());
  statusBar()->addWidget(progressLabel);

  threatmateLabel = new QLabel(QString::fromUtf8("詰めろ確率: 1234"),
			       statusBar());
  threatmateLabel->setAlignment(Qt::AlignHCenter);
  threatmateLabel->setMinimumSize(threatmateLabel->sizeHint());
  statusBar()->addWidget(threatmateLabel);

  filenameLabel = new CopyLabel(QString::fromUtf8("12345678901234567890"),
				statusBar());
  filenameLabel->setAlignment(Qt::AlignHCenter);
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

  const EvalInfo eval = viewer->evalState();
  evalLabel->setText(QString::fromUtf8("評価値: %1 (%2 %3 %4 %5)")
		     .arg(eval.total).arg(eval.opening).arg(eval.ending) 
		     .arg(eval.attack_defense).arg(eval.minor));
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

QPixmap MainWindow::loadPixmap(const QString &name)
{
#if QT_VERSION >= 0x040000
  return QPixmap(":/images/" + name);
#else
  return QPixmap::fromMimeSource(name);
#endif
}
