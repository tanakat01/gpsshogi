/* analyzer.cc
 */
#include "analyzer.h"
#include "eval/eval.h"
#include "quiesce.h"
#include "osl/progress/effect5x3.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/apply_move/applyMove.h"
#include "osl/eval/pieceEval.h"
#include <boost/thread/mutex.hpp>
#include <ext/algorithm>
#include <iostream>
#include <cstdio>

// #define DEBUG_ALL

const double gpsshogi::SigmoidUtil::eps;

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

std::ostream& gpsshogi::operator<<(std::ostream& os, const gpsshogi::MoveData& md)
{
  os << "value " << md.value << " data";
  for (size_t i=0; i<md.diffs.size(); ++i) {
    os << "  " << md.diffs[i].first << " " << md.diffs[i].second;
  }
  return os << "\n";
}

/* ------------------------------------------------------------------------- */

gpsshogi::
PairAnalyzer::PairAnalyzer(Eval *e)
  : eval(e), dimension(e->dimension())
{
}

gpsshogi::
PairAnalyzer::~PairAnalyzer()
{
}

void gpsshogi::
PairAnalyzer::merge(const PairAnalyzer&)
{
}

void gpsshogi::
PairAnalyzer::update(int /*delta*/)
{
}
void gpsshogi::
PairAnalyzer::reset()
{
}

/* ------------------------------------------------------------------------- */

gpsshogi::
LogAnalyzer::LogAnalyzer(Eval *e, const char *filename_x, const char *filename_y)
  : PairAnalyzer(e), name_x(filename_x), name_y(filename_y), lines_x(1), lines_y(1), 
    add_piece_value(false)
{
  fx = fopen(filename_x, "w");
  fy = fopen(filename_y, "w");
}

gpsshogi::
LogAnalyzer::~LogAnalyzer()
{
  fflush(fx);
  fflush(fy);
  fclose(fx);
  fclose(fy);

  const char *tmp = "matrix-tmp.txt"; // unsafe
  {
    unlink(tmp);
    rename(name_x, tmp);
    fx = fopen(name_x, "w");
    fprintf(fx, "%%%%MatrixMarket matrix coordinate real general\n");
    fprintf(fx, "%d %d %d\n", int(lines_y-1), (int)dimension+add_piece_value, (int)lines_x-1);
    FILE *ft = fopen(tmp, "r");
    {
      int x, y, v, read = 0;;
      while (fscanf(ft, "%d %d %d", &x, &y, &v) != EOF) {
	fprintf(fx, "%d %d %d\n", x, y, v); ++read;
      }
      assert(read == (int)lines_x-1);
    }
    fclose(ft);
    fclose(fx);
  }
  {
    unlink(tmp);
    rename(name_y, tmp);
    FILE *fy = fopen(name_y, "w");
    fprintf(fy, "%%%%MatrixMarket matrix array real general\n");
    fprintf(fy, "%d 1\n", int(lines_y-1));
    FILE *ft = fopen(tmp, "r");
    for (size_t i=0; i<lines_y-1; ++i) {
      int y;
      fscanf(ft, "%d", &y);
      fprintf(fy, "%d\n",  y);
    }
    fclose(ft);
    fclose(fy);
  }
  unlink(tmp);
}

void gpsshogi::
LogAnalyzer::analyzePair(int turn_coef, double coef, 
			 const MoveData& selected, const MoveData& sibling)
{
#if 0
  if (turn_coef*selected.piece_value+3*pawn < turn_coef*sibling.piece_value)
    return;
#endif
  static boost::mutex mutex;
  boost::mutex::scoped_lock lk(mutex);

  MoveData::vector_t::const_iterator p = sibling.diffs.begin();
  MoveData::vector_t::const_iterator q = selected.diffs.begin();

  bool has_diff = false;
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
      has_diff = true;
      ++lines_x;
      fprintf(fx, "%d %d %d\n", (int)lines_y, (int)index, (int)diff);
    }
  }
  while (p != sibling.diffs.end()) {
    const int index = p->first;
    const double diff = p->second; // seleceted[index] == 0
    ++p;
    if (fabs(diff) > eps) {
      has_diff = true;
      ++lines_x;
      fprintf(fx, "%d %d %d\n", (int)lines_y, (int)index, (int)diff);
    }
  }
  while (q != selected.diffs.end()) {
    const int index = q->first;
    const double diff = - (q->second); // sibling[index] == 0
    ++q;
    if (fabs(diff) > eps) {
      has_diff = true;
      ++lines_x;
      fprintf(fx, "%d %d %d\n", (int)lines_y, index, (int)diff);
    }
  }

  if (add_piece_value) {
    if (sibling.piece_value != selected.piece_value) {
      has_diff = true;
      ++lines_x;
      fprintf(fx, "%d %d %d\n", (int)lines_y, (int)dimension, sibling.piece_value - selected.piece_value);
    }
  }
  if (has_diff) {
    fprintf(fy, "%d\n", -turn_coef);
    ++lines_y;
  }
}

/* ------------------------------------------------------------------------- */

gpsshogi::
RealAnalyzer::RealAnalyzer(Eval *e)
  : PairAnalyzer(e), total(e->dimension()), errors()
{
}

gpsshogi::
RealAnalyzer::~RealAnalyzer()
{
}

void gpsshogi::
RealAnalyzer::merge(const PairAnalyzer& a)
{
  const RealAnalyzer& ra = dynamic_cast<const RealAnalyzer&>(a);
  errors.merge(ra.errors);
  for (size_t i=0; i<dimension; ++i)
    total[i].merge(ra.total[i]);
}
    
void gpsshogi::
RealAnalyzer::analyzePair(int turn_coef, double coef, 
			  const MoveData& selected, const MoveData& sibling)
{
  const double e = tx((sibling.value - selected.value)*turn_coef, eval->pawnValue());
  errors.add(e);
#ifdef DEBUG_ALL
  std::cerr << "coef " << coef << " " << turn_coef << " " << coef*turn_coef
	    << "\n";
#endif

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
RealAnalyzer::update(int delta)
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
}

void gpsshogi::
RealAnalyzer::reset()
{
  errors.clear();
  for (size_t i=0; i<total.size(); ++i)
    total[i].clear();
}

/* ------------------------------------------------------------------------- */

gpsshogi::
Analyzer::Analyzer(Eval *e, PairAnalyzer *a) 
  : dimension(e->dimension()), eval(e), analyzer(a)
{
}

gpsshogi::
Analyzer::~Analyzer()
{
}

void gpsshogi::Analyzer::merge(const Analyzer& other)
{
  assert(dimension == other.dimension);
  analyzer->merge(*other.analyzer);
}


void gpsshogi::
Analyzer::makeLeaf(HistoryState& state, const MoveVector& pv)
{
  for (MoveVector::const_iterator p=pv.begin(); p!=pv.end(); ++p) {
    state.makeMove(*p);
  }
}

void gpsshogi::
Analyzer::analyzeLeaf(const NumEffectState& state, 
		      const MoveVector& pv, int value,
		      MoveData& data) const
{
  analyzeLeaf(state, pv, *eval, data);
  assert(data.value == value);
}

void gpsshogi::
Analyzer::analyzeLeaf(const NumEffectState& state_org, 
		      const MoveVector& pv, Eval& eval,
		      MoveData& data)
{
  HistoryState state(state_org);
  makeLeaf(state, pv);

  assert(! state.state().inCheck(BLACK));
  assert(! state.state().inCheck(WHITE));

#ifdef DEBUG_ALL
  std::cerr << state;
  std::cerr << value << "\n";
#endif  
  data.clear();
  double value;
  data.diffs.reserve(eval.maxActive()*2);
  eval.features(state, value, data.diffs);
  data.value = (int)value;
#ifndef L1BALL_NO_SORT
  assert(__gnu_cxx::is_sorted(data.diffs.begin(), data.diffs.end()));
#endif
  osl::PieceEval pe(state);
  data.piece_value = pe.value();
#ifdef DEBUG_ALL
  std::cerr << "\n";
#endif
}

void gpsshogi::
Analyzer::analyzePair(const MoveData& selected, const MoveVector& pv_selected,
		      const NumEffectState& state, 
		      const MoveVector& pv, int value)
{
  MoveData sibling;
  analyzeLeaf(state, pv, value, sibling);

#ifdef DEBUG_ALL
  std::cerr << state.getTurn() << "  " << sibling.value << " - " << selected.value << " = "
	    << sibling.value - selected.value << "\n";
#endif

  const int turn_coef = (state.getTurn() == BLACK) ? 1 : -1;
  const double coef = tpx((sibling.value - selected.value)*turn_coef, eval->pawnValue());

  if (fabs(coef) <= eps)		// shortcut
    return;

  analyzer->analyzePair(turn_coef, coef, selected, sibling);
#ifdef DEBUG_ALL
  if (sibling.value != selected.value) {
    HistoryState stack(state);
    std::cerr << "selected " << selected.value << "\n" << pv_selected;
    makeLeaf(stack, pv_selected);
    std::cerr << state;
    stack.setRoot(state);
    std::cerr << selected << "\n";
    std::cerr << "sibling " << sibling.value << "\n" << pv;
    makeLeaf(stack, pv);
    std::cerr << state;
    std::cerr << sibling << "\n";
    std::cerr << "coef " << coef << " " << turn_coef << " " << coef*turn_coef
	      << "\n";
  }
#endif
}

void gpsshogi::
Analyzer::analyzePosition(Quiesce& quiesce,
			  const NumEffectState& state, Move best_move)
{
  MoveData selected;
  MoveVector pv_selected;
  pv_selected.push_back(best_move);
  int value;
  {
    NumEffectState new_state = state;
    ApplyMoveOfTurn::doMove(new_state, best_move);
    quiesce.quiesce(new_state, value, pv_selected);
#ifdef DEBUG_ALL
    std::cerr << "*BEST*\n" << new_state << pv_selected;
#endif
  }
  analyzeLeaf(state, pv_selected, value, selected);

  if (abs(selected.value) == quiesce.infty(BLACK))
    return;
  
  MoveVector moves;
  LegalMoves::generate(state, moves);

  for (MoveVector::const_iterator p=moves.begin(); p!=moves.end(); ++p) {
    if (*p == best_move)
      continue;
    
    MoveVector pv;
    int value;
    {
      NumEffectState new_state = state;
      ApplyMoveOfTurn::doMove(new_state, *p);
      pv.push_back(*p);
      quiesce.quiesce(new_state, value, pv, selected.value-3*eval->pawnValue(), selected.value+3*eval->pawnValue());
    }
    if (abs(value) == quiesce.infty(BLACK))
      continue;

    analyzePair(selected, pv_selected, state, pv, value);
  }
  quiesce.clear();
}

void gpsshogi::
Analyzer::analyzeRecord(NumEffectState& state, const vector<Move>& moves)
{
  Quiesce quiesce(eval, 1, 4);
  // Quiesce quiesce(eval, 0, 5);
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
  analyzer->update(delta);
  reset();
}

void gpsshogi::
Analyzer::reset()
{
  analyzer->reset();
}

boost::shared_ptr<gpsshogi::InstanceData> 
gpsshogi::
Analyzer::makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling)
{
  vector<size_t> dummy;
  return makeInstance(turn_coef, selected, sibling, dummy, 0);
}

void gpsshogi::
Analyzer::makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling, InstanceData& out)
{
  vector<size_t> dummy;
  makeInstance(turn_coef, selected, sibling, dummy, 0, out);
}

boost::shared_ptr<gpsshogi::InstanceData> 
gpsshogi::
Analyzer::makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling,
		       const vector<size_t>& frequency, int min_frequency)
{
  boost::shared_ptr<InstanceData> instance(new InstanceData);
  makeInstance(turn_coef, selected, sibling, frequency, min_frequency, *instance);
  return instance;
}

void
gpsshogi::
Analyzer::makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling,
		       const vector<size_t>& frequency, int min_frequency, InstanceData& instance)
{
  assert(__gnu_cxx::is_sorted(selected.diffs.begin(), selected.diffs.end()));
  assert(__gnu_cxx::is_sorted(sibling.diffs.begin(), sibling.diffs.end()));

  instance.index.reserve(selected.diffs.size()+sibling.diffs.size()+1);
  instance.value.reserve(selected.diffs.size()+sibling.diffs.size()+1);
  instance.y = 1-std::max(0.0, turn_coef); 
  
  MoveData::vector_t::const_iterator p = sibling.diffs.begin();
  MoveData::vector_t::const_iterator q = selected.diffs.begin();

  while (p != sibling.diffs.end() && q != selected.diffs.end()) {
    if (min_frequency) {
      if (frequency[p->first] < min_frequency) {
	++p;
	continue;
      }
      if (frequency[q->first] < min_frequency) {
	++q;
	continue;
      }
    }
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
    if (fabs(diff) > SigmoidUtil::eps) {
      instance.index.push_back(index);
      instance.value.push_back(diff);
    }
  }
  while (p != sibling.diffs.end()) {
    const int index = p->first;
    const double diff = p->second; // seleceted[index] == 0
    ++p;
    if (fabs(diff) > SigmoidUtil::eps) {
      instance.index.push_back(index);
      instance.value.push_back(diff);
    }
  }
  while (q != selected.diffs.end()) {
    const int index = q->first;
    const double diff = - (q->second); // sibling[index] == 0
    ++q;
    if (fabs(diff) > SigmoidUtil::eps) {
      instance.index.push_back(index);
      instance.value.push_back(diff);
    }
  }
}

void
gpsshogi::
Analyzer::makeInstanceOne(double turn_coef, const MoveData& data, 
			  const vector<size_t>& frequency, int min_frequency, InstanceData& instance)
{
  instance.index.reserve(data.diffs.size()+1);
  instance.value.reserve(data.diffs.size()+1);
  instance.y = 1-std::max(0.0, turn_coef);  
  
  for (MoveData::vector_t::const_iterator p = data.diffs.begin();
       p!=data.diffs.end(); ++p) {
    if (min_frequency && frequency[p->first] < min_frequency) 
      continue;
    const int index = p->first;
    double diff = p->second;
    instance.index.push_back(index);
    instance.value.push_back(diff);
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
