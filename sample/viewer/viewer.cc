#include "viewer.h"
#include "moveList.h"
#include "analysisViewer.h"
#include "checkmateViewer.h"
#include "tabchild.h"

#include "gpsshogi/gui/board.h"

#include "osl/apply_move/applyMove.h"
#include "osl/record/csaRecord.h"
#include "osl/search/simpleHashTable.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/eval/compositEval.h"
#include "osl/state/numEffectState.h"

#include <qlayout.h>
#include <qfiledialog.h>
#include <qtabwidget.h>

#include <stdexcept>

class KifuViewer : public TabChild
{
public:
  KifuViewer(QWidget *parent = 0, const char *name = 0);
  void forward();
  void backward();
  void toInitialState();
  void open(const std::string &filename);
  const osl::state::SimpleState& getState() const {
    return board->getState();
  }
  void toggleOrientation() {
    board->toggleOrientation();
  }

  int moveCount() const {
    return index + 1;
  }
  osl::Player turn() const {
    return board->getState().getTurn();
  }
private:
  gpsshogi::gui::Board *board;
  MoveList *list;
  osl::state::SimpleState initialState;
  int index;
};

KifuViewer::KifuViewer(QWidget *parent, const char *name)
  : TabChild(parent, name),
    initialState(osl::state::SimpleState(osl::HIRATE)),
    index(-1)
{
  board = new gpsshogi::gui::Board(osl::state::SimpleState(osl::HIRATE), this);
  list = new MoveList(this);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(list);
  mainLayout->addWidget(board);

  connect(list, SIGNAL(selected(osl::state::SimpleState)),
	  board, SLOT(setState(osl::state::SimpleState)));
}

void KifuViewer::forward()
{
  if (list->count() > 0
      && index < (int)list->count() - 1) // silence compiler
    list->update(++index);
}

void KifuViewer::backward()
{
  if (index >= 0)
    list->update(--index);
}

void KifuViewer::toInitialState()
{
  index = -1;
  list->update(index);
}

void KifuViewer::open(const std::string& filename)
{
  osl::record::csa::CsaFile csaFile(filename);

  initialState = csaFile.getInitialState();
  osl::vector<osl::Move> moves = csaFile.getRecord().getMoves();
  board->setState(initialState);
  list->setState(initialState, moves);
  index = -1;
}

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
  analysisViewer->analyze(kifuViewer->getState());
  showPage(analysisViewer);
}

void Viewer::checkmateSearch()
{
  bool success = checkmateViewer->analyze(kifuViewer->getState());
  if (success)
    showPage(checkmateViewer);
}

void Viewer::toggleOrientation()
{
  kifuViewer->toggleOrientation();
}
