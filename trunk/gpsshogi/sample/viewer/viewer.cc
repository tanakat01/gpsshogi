#include "viewer.h"
#include "tabchild.h"
#include "analysisViewer.h"
#include "checkmateViewer.h"
#include "ntesukiViewer.h"
#include "kifuViewer.h"

#include "osl/apply_move/applyMove.h"
#include "osl/search/simpleHashTable.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/eval/compositEval.h"
#include "osl/state/numEffectState.h"

#include <qlayout.h>
#include <qfiledialog.h>
#include <qtabwidget.h>

#include <stdexcept>

Viewer::Viewer(QWidget *parent, const char *name)
  : QTabWidget(parent, name)
{
  osl::eval::CompositEval::setUp(OSL_DATADIR "sibling-attack.pair");
  kifuViewer = new KifuViewer(this);
  addTab(kifuViewer, "Kifu");
  analysisViewer = new AnalysisViewer(this);
  addTab(analysisViewer, "Analyze position");
  checkmateViewer = new CheckmateViewer(this);
  addTab(checkmateViewer, "Check Search");
  ntesukiViewer = new NtesukiViewer(this);
  addTab(ntesukiViewer, "Ntesuki Search");
#if 0
  connect(list, SIGNAL(selected(osl::state::SimpleState)),
	  this, SLOT(setState(osl::state::SimpleState)));
  connect(list, SIGNAL(selected(int)),
	  this, SLOT(updateIndex(int)));
  connect(list, SIGNAL(selected(osl::state::SimpleState)),
	  board, SLOT(setState(osl::state::SimpleState)));
  connect(board, SIGNAL(moved(osl::Move)),
	  this, SLOT(move(osl::Move)));
#endif
}

int Viewer::evalState()
{
  osl::state::NumEffectState nState(kifuViewer->getState());
  osl::eval::CompositEval eval(nState);
  return eval.value();
}

void Viewer::forward()
{
  TabChild *child = (TabChild *)currentPage();
  child->forward();
}

void Viewer::backward()
{
  TabChild *child = (TabChild *)currentPage();
  child->backward();
}

void Viewer::toInitialState()
{
  TabChild *child = (TabChild *)currentPage();
  child->toInitialState();
}

void Viewer::open(std::string &fileName)
{
  kifuViewer->open(fileName);
}

void Viewer::open()
{
  QFileDialog *dialog = new QFileDialog(this, 0, true);
  dialog->addFilter("CSA (*.csa)");
  if (dialog->exec() == QDialog::Accepted)
  {
    std::string fileName(dialog->selectedFile().ascii());
    open(fileName);
  }
}

int Viewer::moveCount() const
{
  TabChild *child = (TabChild *)currentPage();
  return child->moveCount();
}

osl::Player Viewer::turn() const
{
  TabChild *child = (TabChild *)currentPage();
  return child->turn();
}

// FIXME use board position in current tab
void Viewer::analyze()
{
  bool success = analysisViewer->analyze(kifuViewer->getState());
  if (success)
    showPage(analysisViewer);
}

void Viewer::checkmateSearch()
{
  bool success = checkmateViewer->analyze(kifuViewer->getState());
  if (success)
    showPage(checkmateViewer);
}

void Viewer::ntesukiSearch()
{
  bool success = ntesukiViewer->analyze(kifuViewer->getState());
  if (success)
    showPage(ntesukiViewer);
}

void Viewer::toggleOrientation()
{
  kifuViewer->toggleOrientation();
}
