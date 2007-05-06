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

// #define DEBUG_ALL

/* ------------------------------------------------------------------------- */

namespace 
{
  struct sort_by_index
  {
    bool operator()(const std::pair<int,double>& l, 
		    const std::pair<int,double>& r) const 
    {
      return l.first < r.first;
    }
  };
}

void gpsshogi::MoveData::sort()
{
  std::sort(diffs.begin(), diffs.end(), sort_by_index());
}

/* ------------------------------------------------------------------------- */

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

  DoUndoMoveStack<NumEffectState> stack;
  for (MoveVector::const_iterator p=pv.begin(); p!=pv.end(); ++p) {
    stack.push(state, *p);
  }
#ifdef DEBUG_ALL
  std::cerr << state;
  std::cerr << value << "\n";
#endif  
  data.clear();
  eval->allDifferential(state, data.diffs);
  data.sort();
#ifdef DEBUG_ALL
  std::cerr << "\n";
#endif
}

void gpsshogi::
Analyzer::analyzePair(const MoveData& selected,
		      NumEffectState& state, 
		      const MoveVector& pv, int value)
{
#ifdef DEBUG_ALL
  std::cerr << value << " - " << selected.value << " = "
	    << value - selected.value << "\n";
#endif
  const int turn_coef = (state.getTurn() == BLACK) ? -1 : 1; // note: one move after root
  const double coef = tpx((value - selected.value)*turn_coef);

#ifdef DEBUG_ALL
  if (fabs(coef) <= eps)		// shortcut
    return;
#endif
  const double e = tx((value - selected.value)*turn_coef);
  errors.add(e);
#ifdef DEBUG_ALL
  std::cerr << "coef " << coef << " " << turn_coef << " " << coef*turn_coef
	    << "\n";
#endif
  MoveData sibling(dimension);
  analyzeLeaf(state, pv, value, sibling);

  MoveData::vector_t::const_iterator p = sibling.diffs.begin();
  MoveData::vector_t::const_iterator q = selected.diffs.begin();

  while (p != sibling.diffs.end() && q != selected.diffs.end()) {
    const int index = std::min(p->first, q->first);
    double diff;		// sibling[i] - selected[i];
    if (p->first == q->first) {
      diff = p->second - q->second;
      ++p, ++q;
    }
    else if (p->first < q->first) {
      diff = p->second;		// seleceted[index] == 0
      ++p;
    }
    else {
      assert(p->first > q->first);
      diff = - (q->second);	// sibling[index] == 0
      ++q;
    }
    if (fabs(diff) > eps) {
      total[index].add(coef*turn_coef*diff);
    }
  }
  while (p != sibling.diffs.end()) {
    const int index = p->first;
    const double diff = p->second; // seleceted[index] == 0
    ++p;
    if (fabs(diff) > eps) {
      total[index].add(coef*turn_coef*diff);
    }
  }
  while (q != selected.diffs.end()) {
    const int index = q->first;
    const double diff = - (q->second); // sibling[index] == 0
    ++q;
    if (fabs(diff) > eps) {
      total[index].add(coef*turn_coef*diff);
    }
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
#ifdef DEBUG_ALL
    std::cerr << "*BEST*\n";
#endif
    analyzeLeaf(state, pv, value, selected);
  }

  if (abs(selected.value) == quiesce.infty(BLACK))
    return;
  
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
  Quiesce quiesce(eval, 2, 4);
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
#if 0
    const progress::Effect5x3 progress(state);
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
    if (i < (size_t)PTYPE_SIZE)
      std::cerr << sum << "  ";
    if (total[i].numElements() == 0 || fabs(sum) < eps)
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
