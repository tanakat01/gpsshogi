#include "viewer.h"
#include "moveList.h"
#include "analysisViewer.h"
#include "checkmateViewer.h"

#include "gpsshogi/gui/board.h"

#include "osl/apply_move/applyMove.h"
#include "osl/record/csaRecord.h"
#include "osl/search/simpleHashTable.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/eval/compositEval.h"
#include "osl/state/numEffectState.h"

#include <qlayout.h>
#include <qfiledialog.h>

#include <stdexcept>

Viewer::Viewer(QWidget *parent, const char *name)
  : QWidget(parent, name),
    initialState(osl::state::SimpleState(osl::HIRATE)), index(-1)
{
  osl::eval::CompositEval::setUp(OSL_DATADIR "sibling-attack.pair");
  sstate = initialState;
  board = new gpsshogi::gui::Board(sstate, this);
  list = new MoveList(this);
  analysisViewer = new AnalysisViewer(this);
  analysisViewer->setShown(true);
  checkmateViewer = new CheckmateViewer(this);
  checkmateViewer->setShown(false);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(list);
  mainLayout->addWidget(board);
  mainLayout->addWidget(analysisViewer);
  mainLayout->addWidget(checkmateViewer);

  connect(list, SIGNAL(selected(osl::state::SimpleState)),
	  this, SLOT(setState(osl::state::SimpleState)));
  connect(list, SIGNAL(selected(int)),
	  this, SLOT(updateIndex(int)));
  connect(list, SIGNAL(selected(osl::state::SimpleState)),
	  board, SLOT(setState(osl::state::SimpleState)));
  connect(board, SIGNAL(moved(osl::Move)),
	  this, SLOT(move(osl::Move)));
}

int Viewer::evalState()
{
  osl::state::NumEffectState nState(sstate);
  osl::eval::CompositEval eval(nState);
  return eval.value();
}

void Viewer::move(osl::Move m)
{
  osl::ApplyMoveOfTurn::doMove(sstate, m);
  emit statusChanged();
}

void Viewer::setState(osl::SimpleState s)
{
  if (! (sstate == s))
  {
    sstate = s;
    emit statusChanged();
  }
}

void Viewer::forward()
{
  if (list->count() > 0
      && index < (int)list->count() - 1) // silence compiler
    list->update(++index);
}

void Viewer::backward()
{
  if (index >= 0)
    list->update(--index);
}

void Viewer::toInitialState()
{
  index = -1;
  list->update(index);
}

void Viewer::updateIndex(int i)
{
  index = i;
}

void Viewer::open(std::string &fileName)
{
  osl::record::csa::CsaFile csaFile(fileName);

  initialState = csaFile.getInitialState();
  sstate = initialState;
  moves = csaFile.getRecord().getMoves();
  board->setState(sstate);
  list->setState(initialState, moves);
  index = -1;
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

void Viewer::analyze()
{
  checkmateViewer->setShown(false);
  analysisViewer->setShown(true);
  analysisViewer->analyze(sstate);
}

void Viewer::checkmateSearch()
{
  checkmateViewer->setShown(true);
  analysisViewer->setShown(false);
  checkmateViewer->analyze(sstate);
#if 0
  // see checkstate.cc:300
  ProofTreeDepth depth_analyzer;
  const unsigned int depth = depth_analyzer.depth(record, false);
#endif
}
