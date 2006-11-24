/* analyzer.cc
 */
#include "analyzer.h"
#include "eval.h"
#include "quiesce.h"
#include "osl/progress/effect5x3.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/apply_move/doUndoMoveStack.h"
#include "osl/apply_move/applyMove.h"
#include <iostream>

gpsshogi::
Analyzer::Analyzer(Eval *e) 
  : total(e->dimension()), errors(),
    dimension(e->dimension()), eval(e)
{
}

gpsshogi::
Analyzer::~Analyzer()
{
}

void gpsshogi::Analyzer::merge(const Analyzer& other)
{
  assert(dimension == other.dimension);
  errors.merge(other.errors);
  for (size_t i=0; i<dimension; ++i)
    total[i].merge(other.total[i]);
}


void gpsshogi::
Analyzer::analyzeLeaf(NumEffectState& state, 
		      const MoveVector& pv, int value,
		      MoveData& data) const
{
  data.value = value;
  data.diffs.resize(dimension);

  DoUndoMoveStack<NumEffectState> stack;
  for (MoveVector::const_iterator p=pv.begin(); p!=pv.end(); ++p) {
    stack.push(state, *p);
  }
  for (size_t i=0; i<dimension; ++i) {
    data.diffs[i] = eval->differential(state, i);
  }
}

void gpsshogi::
Analyzer::analyzePair(const MoveData& selected,
		      NumEffectState& state, 
		      const MoveVector& pv, int value)
{
  const int turn_coef = (state.getTurn() == BLACK) ? -1 : 1; // note: one move after root
  const double coef = tpx((value - selected.value)*turn_coef);
  if (coef < eps)		// shortcut
    return;
  errors.add(tx((value - selected.value)*turn_coef));

  MoveData sibling;
  analyzeLeaf(state, pv, value, sibling);

  for (size_t i=0; i<dimension; ++i) {
    total[i].add(coef*turn_coef*(sibling.diffs[i] - selected.diffs[i]));
  }
}

void gpsshogi::
Analyzer::analyzePosition(Quiesce& quiesce,
			  NumEffectState& state, Move best_move)
{
  MoveData selected;
  {
    DoUndoMoveLock l(state, best_move);
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv);
    analyzeLeaf(state, pv, value, selected);
  }

  if (abs(selected.value) == quiesce.infty(BLACK))
    return;
  
  // std::cerr << state << best_move << selected.value << "\n";
  
  MoveVector moves;
  LegalMoves::generate(state, moves);

  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p) {
    if (*p == best_move)
      continue;

    DoUndoMoveLock l(state, *p);
    MoveVector pv;
    int value;
    quiesce.quiesce(state, value, pv, selected.value-300, selected.value+300);

    if (abs(value) == quiesce.infty(BLACK))
      continue;
    analyzePair(selected, state, pv, value);
  }
  quiesce.clear();
}

void gpsshogi::
Analyzer::analyzeRecord(NumEffectState& state, const vector<Move>& moves)
{
  Quiesce quiesce(eval);
  for (size_t j=0; j<moves.size(); j++) {
    const Position opponent_king 
      = state.getKingPosition(alt(state.getTurn()));
    const Player turn = state.getTurn();
    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (state.hasEffectBy(turn, opponent_king)) {
      std::cerr << "e"; // state;
      break;
    }
    analyzePosition(quiesce, state, moves[j]);
    ApplyMoveOfTurn::doMove(state, moves[j]);

    const progress::Effect5x3 progress(state);
#if 0
    if (progress.progress16().value() > 8) // ignore near endgame
      break;
#endif
  }
}

void gpsshogi::
Analyzer::update(int delta)
{
  for (size_t i=0; i<dimension; ++i) {
    const double sum = total[i].getAverage()*total[i].numElements();
    std::cerr << sum << "  ";
    if (fabs(sum) < eps)
      continue;
    const int d = (fabs(sum) < 0.1) ? 1 : delta;
    if (sum > 0)
      eval->add(i, d);
    else
      eval->add(i, -d);
  }
  std::cerr << std::endl;
  reset();
}

void gpsshogi::
Analyzer::reset()
{
  errors.clear();
  for (size_t i=0; i<total.size(); ++i)
    total[i].clear();
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
