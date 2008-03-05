#include "quiescenceViewer.h"
#include "quiescenceTree.h"
#include "quiescencesearchdialog.h"

#include "gpsshogi/gui/board.h"

#include "osl/eval/pieceEval.h"
#include "osl/eval/progressEval.h"
#ifdef USE_EACH_PLAYER_PROGRESS_PLAYER
#  include "osl/eval/eachPlayerAttackDefense.h"
#endif
#include "osl/eval/ppair/piecePairEval.h"
#include "osl/search/quiescenceSearch.h"
#include "osl/checkmate/dualCheckmateSearcher.h"
#include "osl/apply_move/applyMove.h"

#include <qcombobox.h>
#include <qlayout.h>
#include <iostream>

QuiescenceViewer::QuiescenceViewer(QWidget *parent, const char *name)
  : BoardAndListTabChild(parent, name)
{
  moveTree = new QuiescenceTree(this);

  QHBoxLayout *mainLayout = new QHBoxLayout(this);
  mainLayout->addWidget(board);
  mainLayout->addWidget(moveTree);

  init();
}

bool QuiescenceViewer::analyze(const osl::state::SimpleState& s,
			       const osl::stl::vector<osl::Move>& moves)
{
  return analyze(s, moves, osl::search::QSearchTraits::MaxDepth);
}


bool QuiescenceViewer::analyzeHalfDepth(const osl::state::SimpleState& s,
					const osl::stl::vector<osl::Move>& moves)
{
  return analyze(s, moves, osl::search::QSearchTraits::MaxDepth / 2);
}

bool QuiescenceViewer::analyze(const osl::state::SimpleState& s,
			       const osl::stl::vector<osl::Move>& moves,
			       int depth)
{
  boost::scoped_ptr<QuiescenceSearchDialog> dialog(new QuiescenceSearchDialog(this));
  int result = dialog->exec();
  if (result != QDialog::Accepted)
    return false;
  initialState = s;
  for (size_t i = 0; i < moves.size(); i++)
  {
    osl::ApplyMoveOfTurn::doMove(initialState, moves[i]);
  }
  board->setState(initialState);
  const osl::Move last_move = (moves.size() > 0) 
      ? moves[moves.size() - 1] 
      : osl::Move::PASS(osl::alt(initialState.getTurn()));
 
#ifdef USE_EACH_PLAYER_PROGRESS_PLAYER
  if (dialog->algorithmComboBox->currentText() == "Each Progress Eval")
  {
    analyze<osl::eval::EachPlayerAttackDefense>(initialState, last_move, depth);
  }
  else
#endif
    if (dialog->algorithmComboBox->currentText() == "Progress Eval")
  {
    analyze<osl::eval::ProgressEval>(initialState, last_move, depth);
  }
  else if (dialog->algorithmComboBox->currentText() == "Piece Eval")
  {
    analyze<osl::eval::PieceEval>(initialState, last_move, depth);
  }
  else
    abort(); // shouldn't happen
  return true;
}

template <class Eval>
void QuiescenceViewer::analyze(const osl::state::SimpleState& s,
			       const osl::Move last_move,
			       int depth)
{
  typedef osl::search::QuiescenceSearch<Eval> qsearch_t;
  osl::state::HashEffectState state(s);
  table.reset(new osl::search::SimpleHashTable(100000, -16, false));
  osl::search::SearchStateCore::checkmate_t checkmate_searcher;
  osl::search::SearchStateCore core(state, checkmate_searcher);
  qsearch_t qs(core, *table);

  Eval ev(state);
  assert(! last_move.isInvalid());
  qs.search(state.getTurn(), ev, last_move, depth);
  std::cerr << "#quiescence " << qs.nodeCount() << "\n";
  const osl::hash::HashKey& key = state.getHash();
  ((QuiescenceTree *)moveTree)->showRecord(key, state, &*table);
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
