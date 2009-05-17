/* openMidEnding.cc
 */
#include "eval/openMidEnding.h"
#include "eval/progress.h"
#include "eval/pieceStand.h"
#include "eval/pin.h"
#include "eval/piecePair.h"
#include "eval/mobility.h"
#include "eval/piecePair.h"
#include "eval/kingEval.h"
#include "eval/minorPiece.h"
#include "eval/majorPiece.h"
#include "eval/ptypeAttacked.h"
#include "eval/ptypeEval.h"
#include "eval/pieceEvalComponent.h"
#include "eval/ptypeEval.h"
#include "osl/progress/experimental/testProgress.h"
#include "osl/stl/stack.h"

#include <iomanip>
#include <fstream>
#include <iostream>

gpsshogi::
OpenMidEndingBase::OpenMidEndingBase(bool p)
  : progress_max_16(p)
{
  assert(osl::progress::experimental::TestProgress::initialized());
}

gpsshogi::
OpenMidEndingBase::~OpenMidEndingBase()
{
}

void gpsshogi::
OpenMidEndingBase::addFinished()
{
  dim = max_active = 0;
  for (size_t i = 0; i < flat.size(); ++i)
  {
    dim += flat[i].dimension();
    max_active += flat[i].maxActive();
  }
  for (size_t i = 0; i < opening.size(); ++i)
  {
    dim += opening[i].dimension();
    max_active += opening[i].maxActive();
  }
  for (size_t i = 0; i < midgame.size(); ++i)
  {
    dim += midgame[i].dimension();
    max_active += midgame[i].maxActive();
  }
  for (size_t i = 0; i < endgame.size(); ++i)
  {
    dim += endgame[i].dimension();
    max_active += endgame[i].maxActive();
  }
  for (size_t i = 0; i < triple.size(); ++i)
  {
    dim += triple[i].dimension();
    max_active += triple[i].maxActive();
  }
}

int gpsshogi::OpenMidEndingBase::progressMax() const
{
  if (progress_max_16)
    return 16;
  return osl::progress::experimental::TestProgress::maxProgress();
}


int gpsshogi::OpenMidEndingBase::progress(const NumEffectState &state) const
{
  osl::progress::experimental::TestProgress progress(state);
  return this->progress(progress.progress());
}

int gpsshogi::OpenMidEndingBase::progress(int progress_value) const
{
  if (progress_max_16)
    return progress_value*16/(1+progress::experimental::TestProgress::maxProgress()); // [0:15]
  return progress_value;
}

size_t gpsshogi::
OpenMidEndingBase::maxActive() const
{
  return max_active;
}

class gpsshogi::OpenMidEndingBase::Stack : public EvalValueStack
{
  const OpenMidEndingBase *eval;
  enum { OthersLimit = 128 };
  struct Entry
  {
    int sum;
    progress::experimental::TestProgress progress;
    CArray<int,OthersLimit> flat;
    CArray<int,OthersLimit> opening;
    CArray<int,OthersLimit> midgame;
    CArray<int,OthersLimit> endgame;
    bool opening_valid, endgame_valid;
    CArray<MultiInt ,OthersLimit> triple;
    Entry() : sum(0), progress(NumEffectState()) {}
  };
  osl::stack<Entry> values;
public:  
  Stack(OpenMidEndingBase *ev, const NumEffectState& state) : eval(ev) { 
    assert((int)eval->flat.size() <= OthersLimit);
    assert((int)eval->opening.size() <= OthersLimit);
    assert((int)eval->midgame.size() <= OthersLimit);
    assert((int)eval->endgame.size() <= OthersLimit);
    assert((int)eval->triple.size() <= OthersLimit);
    Entry e;
    e.sum = 0;
    e.progress = progress::experimental::TestProgress(state);
    const int progress = eval->progress(e.progress.progress()), progress_max = ev->progressMax(), c = progress_max/2;
    e.opening_valid = e.endgame_valid = false;
    for (size_t i=0; i<eval->flat.size(); ++i)
      e.flat[i] = eval->flat[i].eval(state);
    if (progress < c) {
      e.opening_valid = true;
      for (size_t i=0; i<eval->opening.size(); ++i)
	e.opening[i] = eval->opening[i].eval(state);
    }
    for (size_t i=0; i<eval->midgame.size(); ++i)
      e.midgame[i] = eval->midgame[i].eval(state);
    if (progress > c) {
      e.endgame_valid = true;
      for (size_t i=0; i<eval->endgame.size(); ++i)
	e.endgame[i] = eval->endgame[i].eval(state);
    }
    MultiInt multi_sum;
    for (size_t i=0; i<eval->triple.size(); ++i) {
      e.triple[i] = eval->triple[i].evalMulti(state);
      multi_sum += e.triple[i];
    }
    // sum
    for (size_t i=0; i<eval->flat.size(); ++i)
      e.sum += e.flat[i] * progress_max;
    if (progress < c) {
      for (size_t i=0; i<eval->opening.size(); ++i)
	e.sum += e.opening[i] * 2*(c - progress);
      for (size_t i=0; i<eval->midgame.size(); ++i)
	e.sum += e.midgame[i] * 2*progress;
      e.sum += multi_sum[0] * 2*(c - progress);
      e.sum += multi_sum[1] * 2*progress;
    }
    else {
      assert(progress >= c);
      for (size_t i=0; i<eval->midgame.size(); ++i)
	e.sum += e.midgame[i] * 2*(progress_max - progress);
      for (size_t i=0; i<eval->endgame.size(); ++i)
	e.sum += e.endgame[i] * 2*(progress - c);
      e.sum += multi_sum[1] * 2*(progress_max - progress);
      e.sum += multi_sum[2] * 2*(progress - c);
    }
    values.push(e);
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.sum = 0;
    e.progress.update(new_state, moved);
    const int progress_max = eval->progressMax(), c = progress_max/2;
    const int progress = eval->progress(e.progress.progress());
    for (size_t i=0; i<eval->flat.size(); ++i)
    {
      if (const ProgressBonus2 *p = dynamic_cast<const ProgressBonus2*>(&(eval->flat[i])))
	e.flat[i] = p->eval(e.progress.progress16(BLACK), e.progress.progress16(WHITE));
      else
	e.flat[i] = eval->flat[i].evalWithUpdate(new_state, moved, e.flat[i]);
    }
    if (progress < c) 
    {
      if (e.opening_valid) 
      {
	for (size_t i=0; i<eval->opening.size(); ++i)
	  e.opening[i] = eval->opening[i].evalWithUpdate(new_state, moved, e.opening[i]);
      }
      else 
      {
	for (size_t i=0; i<eval->opening.size(); ++i)
	  e.opening[i] = eval->opening[i].eval(new_state);
	e.opening_valid = true;
      }
    }
    else
      e.opening_valid = false;

    for (size_t i=0; i<eval->midgame.size(); ++i)
      e.midgame[i] = eval->midgame[i].evalWithUpdate(new_state, moved, e.midgame[i]);

    if (progress > c) 
    {
      if (e.endgame_valid) 
      {
	for (size_t i=0; i<eval->endgame.size(); ++i)
	  e.endgame[i] = eval->endgame[i].evalWithUpdate(new_state, moved, e.endgame[i]);
      }
      else 
      {
	for (size_t i=0; i<eval->endgame.size(); ++i)
	  e.endgame[i] = eval->endgame[i].eval(new_state);
	e.endgame_valid = true;
      }
    }
    else
      e.endgame_valid = false;

    MultiInt multi_sum;
    for (size_t i=0; i<eval->triple.size(); ++i) {
      e.triple[i] = eval->triple[i].evalWithUpdateMulti(new_state, moved, e.triple[i]);
      multi_sum += e.triple[i];
    }
    // sum
    for (size_t i=0; i<eval->flat.size(); ++i)
      e.sum += e.flat[i] * progress_max;
    if (progress < c) {
      for (size_t i=0; i<eval->opening.size(); ++i)
	e.sum += e.opening[i] * 2*(c - progress);
      for (size_t i=0; i<eval->midgame.size(); ++i)
	e.sum += e.midgame[i] * 2*progress;
      e.sum += multi_sum[0] * 2*(c - progress);
      e.sum += multi_sum[1] * 2*progress;
    }
    else {
      assert(progress >= c);
      for (size_t i=0; i<eval->midgame.size(); ++i)
	e.sum += e.midgame[i] * 2*(progress_max - progress);
      for (size_t i=0; i<eval->endgame.size(); ++i)
	e.sum += e.endgame[i] * 2*(progress-c);
      e.sum += multi_sum[1] * 2*(progress_max - progress);
      e.sum += multi_sum[2] * 2*(progress-c);
    }
    values.push(e);
  }
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top().sum; }
};

gpsshogi::EvalValueStack * gpsshogi::
OpenMidEndingBase::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
OpenMidEndingBase::pawnValue() const
{
  return 128.0 * progressMax();
}

int gpsshogi::
OpenMidEndingBase::progressIndependentValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<flat.size(); ++i) 
  {
    int value = flat[i].eval(state);
    sum += value;
  }
  return sum;
}
int gpsshogi::
OpenMidEndingBase::openingValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<opening.size(); ++i)
    sum += opening[i].eval(state);
  for (size_t i = 0; i < triple.size(); ++i)
    sum += triple[i].evalMulti(state)[0];
  return sum;
}
int gpsshogi::
OpenMidEndingBase::midgameValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<midgame.size(); ++i)
    sum += midgame[i].eval(state);
  for (size_t i = 0; i < triple.size(); ++i)
    sum += triple[i].evalMulti(state)[1];
  return sum;
}
int gpsshogi::
OpenMidEndingBase::endgameValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<endgame.size(); ++i)
    sum += endgame[i].eval(state);
  for (size_t i = 0; i < triple.size(); ++i)
    sum += triple[i].evalMulti(state)[2];
  return sum;
}

int gpsshogi::
OpenMidEndingBase::eval(const NumEffectState& state) const
{
  // TODO: optimize this to use "tri" more effectively.
  const int progress_max = progressMax(), c = progress_max/2;
  const int progress = this->progress(state);
  int sum = progressIndependentValue(state) * progress_max;
  if (progress < c) 
  {
    sum += openingValue(state) * 2*(c - progress);
    sum += midgameValue(state) * 2*progress;
  }
  else 
  {
    sum += midgameValue(state) * 2*(progress_max - progress);
    sum += endgameValue(state) * 2*(progress - c);
  }
  return sum;
}

bool gpsshogi::
OpenMidEndingBase::load(const char *filename)
{
  boost::scoped_array<double> values(new double[dimension()]);
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  setWeight(&values[0]);
  return is;
}

void gpsshogi::
OpenMidEndingBase::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<flat.size(); ++i) {
    for (size_t j=0; j<flat[i].dimension(); ++j)
      os << flat[i].value(j) << std::endl;
  }
  for (size_t i=0; i<opening.size(); ++i) {
    for (size_t j=0; j<opening[i].dimension(); ++j)
      os << opening[i].value(j) << std::endl;
  }
  for (size_t i=0; i<midgame.size(); ++i) {
    for (size_t j=0; j<midgame[i].dimension(); ++j)
      os << midgame[i].value(j) << std::endl;
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    for (size_t j=0; j<endgame[i].dimension(); ++j)
      os << endgame[i].value(j) << std::endl;
  }
  for (size_t i=0; i<triple.size(); ++i) {
    for (size_t j=0; j<triple[i].dimension(); ++j)
      os << triple[i].value(j) << std::endl;
  }
  std::string f = filename;
  std::cerr << f << " " << f.find(".txt") << " " << f.substr(0, f.find(".txt")) + "-info.txt" << std::endl;
  
  if (f.find(".txt") != f.npos) {
    f = f.substr(0, f.find(".txt")) + "-info.txt";
    std::ofstream os(f.c_str());

    const time_t now = time(0);
    char ctime_buf[64];
    os << "# generated " << ctime_r(&now, ctime_buf);
    os << "#* flat" << std::endl;
    for (size_t i=0; i<flat.size(); ++i) 
      os << flat[i].name() << " " << flat[i].dimension() << std::endl;
    os << "#* opening" << std::endl;
    for (size_t i=0; i<opening.size(); ++i) 
      os << opening[i].name() << " " << opening[i].dimension() << std::endl;
    os << "#* midgame" << std::endl;
    for (size_t i=0; i<midgame.size(); ++i) 
      os << midgame[i].name() << " " << midgame[i].dimension() << std::endl;
    os << "#* endgame" << std::endl;
    for (size_t i=0; i<endgame.size(); ++i) 
      os << endgame[i].name() << " " << endgame[i].dimension() << std::endl;
    os << "#* triple" << std::endl;
    for (size_t i=0; i<triple.size(); ++i) 
      os << triple[i].name() << " " << triple[i].dimension() << std::endl;
  }
}

void gpsshogi::
OpenMidEndingBase::setWeight(const double *w)
{
  double pawn = 1.0;
  // assuming we have PieceEval
  pawn = 128.0/w[PAWN];
  int dim = 0;
  for (size_t i=0; i<flat.size(); ++i) {
    flat[i].setWeightScale(&w[0]+dim, pawn);
    dim += flat[i].dimension();
  }
  for (size_t i=0; i<opening.size(); ++i) {
    opening[i].setWeightScale(&w[0]+dim, pawn);
    dim += opening[i].dimension();
  }
  for (size_t i=0; i<midgame.size(); ++i) {
    midgame[i].setWeightScale(&w[0]+dim, pawn);
    dim += midgame[i].dimension();
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    endgame[i].setWeightScale(&w[0]+dim, pawn);
    dim += endgame[i].dimension();
  }
  for (size_t i=0; i<triple.size(); ++i) {
    triple[i].setWeightScale(&w[0]+dim, pawn);
    dim += triple[i].dimension();
  }
}

void gpsshogi::
OpenMidEndingBase::saveWeight(double *w) const
{
  int dim = 0;
  for (size_t i=0; i<flat.size(); ++i) {
    flat[i].saveWeight(&w[0]+dim);
    dim += flat[i].dimension();
  }
  for (size_t i=0; i<opening.size(); ++i) {
    opening[i].saveWeight(&w[0]+dim);
    dim += opening[i].dimension();
  }
  for (size_t i=0; i<midgame.size(); ++i) {
    midgame[i].saveWeight(&w[0]+dim);
    dim += midgame[i].dimension();
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    endgame[i].saveWeight(&w[0]+dim);
    dim += endgame[i].dimension();
  }
  for (size_t i=0; i<triple.size(); ++i) {
    triple[i].saveWeight(&w[0]+dim);
    dim += triple[i].dimension();
  }
}

void gpsshogi::
OpenMidEndingBase::features(const NumEffectState& state, double& value,
			       vector<std::pair<int, double> >& out,
			       int offset) const
{
  const int progress_max = progressMax(), c = progress_max/2;
  const int progress = this->progress(state);
  int dim = 0;
  for (size_t i=0; i<flat.size(); ++i) {
    double his_value = 0.0;
    flat[i].features(state, his_value, out, offset+dim);
    value += his_value * progress_max;
    dim += flat[i].dimension();
  }
  size_t start = out.size();
  for (size_t i = 0; i < start; ++i) {
    out[i].second *= progress_max;
  }
  start = out.size();
  for (size_t i=0; i<opening.size(); ++i) {
    if (progress < c) {
      double his_value = 0.0;
      opening[i].features(state, his_value, out, offset+dim);
      value += his_value * 2*(c - progress);
    }
    dim += opening[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= 2*(c - progress);
  }
  start = out.size();
  const int scale = (progress < c) ? (2*progress) : (2*(progress_max - progress));
  for (size_t i=0; i<midgame.size(); ++i) {
    if (progress) {
      double his_value = 0.0;
      midgame[i].features(state, his_value, out, offset+dim);
      value += his_value * scale;
    }
    dim += midgame[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= scale;
  }
  start = out.size();
  for (size_t i=0; i<endgame.size(); ++i) {
    if (progress > c) {
      double his_value = 0.0;
      endgame[i].features(state, his_value, out, offset+dim);
      value += his_value * 2*(progress-c);
    }
    dim += endgame[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= 2*(progress-c);
  }
  start = out.size();
  MultiInt multi_sum;
  for (size_t i=0; i<triple.size(); ++i) {
    MultiInt his_value;
    triple[i].featuresMulti(state, his_value, out, offset+dim,
			    progress, progress_max);
    multi_sum += his_value;
    dim += triple[i].dimension();
  }
  if (progress < c) 
  {
    value += multi_sum[0] * 2*(c - progress);
    value += multi_sum[1] * 2*progress;
  }
  else 
  {
    value += multi_sum[1] * 2*(progress_max - progress);
    value += multi_sum[2] * 2*(progress - c);
  }
  assert(out.size() <= maxActive());
}

void gpsshogi::
OpenMidEndingBase::showSummary(std::ostream& os) const
{
  for (size_t i=0; i<flat.size(); ++i)
    flat[i].showSummary(os);
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].showSummary(os);
  for (size_t i=0; i<midgame.size(); ++i)
    midgame[i].showSummary(os);
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].showSummary(os);
  for (size_t i=0; i<triple.size(); ++i)
    triple[i].showSummary(os);
}

void gpsshogi::
OpenMidEndingBase::showAll(std::ostream& os) const
{
  for (size_t i=0; i<flat.size(); ++i)
    flat[i].showAll(os);
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].showAll(os);
  for (size_t i=0; i<midgame.size(); ++i)
    midgame[i].showAll(os);
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].showAll(os);
  for (size_t i=0; i<triple.size(); ++i)
    triple[i].showAll(os);
}

void gpsshogi::
OpenMidEndingBase::setRandom()
{
  for (size_t i=0; i<flat.size(); ++i)
    flat[i].setRandom();
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].setRandom();
  for (size_t i=0; i<midgame.size(); ++i)
    midgame[i].setRandom();
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].setRandom();
  for (size_t i=0; i<triple.size(); ++i)
    triple[i].setRandom();
}

int gpsshogi::
OpenMidEndingBase::pieceValue(const NumEffectState& state, Piece p) const
{
  int sum = 0;
  for (size_t i=0; i<flat.size(); ++i)
    sum += flat[i].pieceValue(state, p);
  for (size_t i=0; i<opening.size(); ++i)
    sum += opening[i].pieceValue(state, p);
  for (size_t i=0; i<midgame.size(); ++i)
    sum += midgame[i].pieceValue(state, p);
  for (size_t i=0; i<endgame.size(); ++i)
    sum += endgame[i].pieceValue(state, p);
  for (size_t i=0; i<triple.size(); ++i)
    sum += triple[i].pieceValue(state, p);
  return sum;
}

bool gpsshogi::
OpenMidEndingBase::hasPieceValue() const
{
  return true;
}

void gpsshogi::
OpenMidEndingBase::showEvalSummary(const NumEffectState& state) const
{
  for (int y=1; y<=9; ++y) {
    for (int x=9; x>=1; --x) {
      const Position position(x,y);
      const Piece piece = state.getPieceOnBoard(position);
      if (piece.isPiece())
	std::cerr << std::setw(4) << pieceValue(state, piece);
      else
	std::cerr << "    ";
    }
    std::cerr << "\n";
  }
}

/* ------------------------------------------------------------------------- */

gpsshogi::OpenMidEndingForTest::
OpenMidEndingForTest(int richness) : OpenMidEndingBase(true)
{
  flat.push_back(new PieceEvalComponent);
  if (richness > 0) 
  {
    midgame.push_back(new PieceEvalComponent);
    endgame.push_back(new PieceEvalComponent);
  }
  addFinished();
}

gpsshogi::OpenMidEndingForTest::
~OpenMidEndingForTest()
{
}

/* ------------------------------------------------------------------------- */

gpsshogi::KOpenMidEnding::
KOpenMidEnding() : OpenMidEndingBase(true)
{
  flat.push_back(new PieceEvalComponent);
  flat.push_back(new PiecePair);
  flat.push_back(new King25Effect);
  flat.push_back(new King25EffectY);
  flat.push_back(new ProgressBonus2);
  flat.push_back(new ProgressBonusAttackDefense);
  flat.push_back(new ProgressBonusAttackDefenseAll);
  // 
  opening.push_back(new PieceStand);
  opening.push_back(new Pin);
  opening.push_back(new King25EffectEach);
  opening.push_back(new PawnDrop);
  opening.push_back(new PawnDrop(false));
  opening.push_back(new NoPawnOnStand);
  opening.push_back(new GoldRetreat);
  opening.push_back(new SilverRetreat);
  opening.push_back(new KnightAdvance);
  opening.push_back(new AllMajor);
  opening.push_back(new KingXBlocked);
  opening.push_back(new KingXBlockedY);
  opening.push_back(new AllGold);
  opening.push_back(new PtypeX);
  opening.push_back(new PtypeY);
  opening.push_back(new AnagumaEmpty);
  opening.push_back(new NonPawnPieceStand);
  opening.push_back(new King25Effect(false));
  opening.push_back(new King25EffectY(false));
  opening.push_back(new RookMobility);
  opening.push_back(new BishopMobility);
  opening.push_back(new LanceMobility);
  opening.push_back(new RookEffect);
  opening.push_back(new RookEffect(false));
  opening.push_back(new BishopEffect);
  opening.push_back(new BishopEffect(false));
  opening.push_back(new PawnAdvance);
  opening.push_back(new PawnDropY(false));
  opening.push_back(new PawnDropY);
  opening.push_back(new KnightCheck);
  // 
  midgame.push_back(new PieceStand);
  midgame.push_back(new Pin);
  midgame.push_back(new King25EffectEach);
  midgame.push_back(new PawnDrop);
  midgame.push_back(new PawnDrop(false));
  midgame.push_back(new NoPawnOnStand);
  midgame.push_back(new GoldRetreat);
  midgame.push_back(new SilverRetreat);
  midgame.push_back(new KnightAdvance);
  midgame.push_back(new AllMajor);
  midgame.push_back(new KingXBlocked);
  midgame.push_back(new KingXBlockedY);
  midgame.push_back(new AllGold);
  midgame.push_back(new PtypeX);
  midgame.push_back(new PtypeY);
  midgame.push_back(new AnagumaEmpty);
  midgame.push_back(new NonPawnPieceStand);
  midgame.push_back(new King25Effect(false));
  midgame.push_back(new King25EffectY(false));
  midgame.push_back(new RookMobility);
  midgame.push_back(new BishopMobility);
  midgame.push_back(new LanceMobility);
  midgame.push_back(new RookEffect);
  midgame.push_back(new RookEffect(false));
  midgame.push_back(new BishopEffect);
  midgame.push_back(new BishopEffect(false));
  midgame.push_back(new PawnAdvance);
  midgame.push_back(new PawnDropY(false));
  midgame.push_back(new PawnDropY);
  midgame.push_back(new KnightCheck);
  //
  endgame.push_back(new PieceStand);
  endgame.push_back(new Pin);
  endgame.push_back(new King25EffectEach);
  endgame.push_back(new PawnDrop);
  endgame.push_back(new PawnDrop(false));
  endgame.push_back(new NoPawnOnStand);
  endgame.push_back(new GoldRetreat);
  endgame.push_back(new SilverRetreat);
  endgame.push_back(new KnightAdvance);
  endgame.push_back(new AllMajor);
  endgame.push_back(new KingXBlocked);
  endgame.push_back(new KingXBlockedY);
  endgame.push_back(new AllGold);
  endgame.push_back(new PtypeX);
  endgame.push_back(new PtypeY);
  endgame.push_back(new AnagumaEmpty);
  endgame.push_back(new NonPawnPieceStand);
  endgame.push_back(new King25Effect(false));
  endgame.push_back(new King25EffectY(false));
  endgame.push_back(new RookMobility);
  endgame.push_back(new BishopMobility);
  endgame.push_back(new LanceMobility);
  endgame.push_back(new RookEffect);
  endgame.push_back(new RookEffect(false));
  endgame.push_back(new BishopEffect);
  endgame.push_back(new BishopEffect(false));
  endgame.push_back(new PawnAdvance);
  endgame.push_back(new PawnDropY(false));
  endgame.push_back(new PawnDropY);
  endgame.push_back(new KnightCheck);
  triple.push_back(new PieceKingRelativeStages);
  triple.push_back(new EvalComponentStages(new NonPawnPieceStandCombination));
  triple.push_back(new EvalComponentStages(new NonPawnPieceStandTurn));
  triple.push_back(new King25EffectEachXStages);
  triple.push_back(new King25EffectEachYStages);
  triple.push_back(new EvalComponentStages(new RookPawnY));
  triple.push_back(new RookEffectPieceStages);
  triple.push_back(new BishopEffectPieceStages);
  triple.push_back(new EvalComponentStages(new PieceStandY));
  triple.push_back(new EvalComponentStages(new RookEffectPieceKingRelative));
  triple.push_back(new EvalComponentStages(new BishopEffectPieceKingRelative));
  triple.push_back(new EvalComponentStages(new RookPawnYX));
  triple.push_back(new EvalComponentStages(new PawnPtypeOPtypeO));
  triple.push_back(new EvalComponentStages(new CanCheckNonPawnPieceStandCombination));
  triple.push_back(new EvalComponentStages(new PromotedMinorPieces));
  triple.push_back(new EvalComponentStages(new PieceKingRelativeNoSupport));
  triple.push_back(new EvalComponentStages(new NonPawnAttacked));
  triple.push_back(new PtypeYYStages);
  triple.push_back(new EvalComponentStages(new PawnPtypeOPtypeOY));
  triple.push_back(new EvalComponentStages(new PawnDropX));
  triple.push_back(new EvalComponentStages(new King3Pieces));
  triple.push_back(new EvalComponentStages(new King3PiecesXY));
  triple.push_back(new King25EffectEachXYStages);
  triple.push_back(new EvalComponentStages(new BishopHead));
  triple.push_back(new EvalComponentStages(new BishopHeadKingRelative));
  triple.push_back(new EvalComponentStages(new KnightCheckY));
  triple.push_back(new EvalComponentStages(new KnightHead));
  triple.push_back(new EvalComponentStages(new RookPromoteDefense));
  triple.push_back(new EvalComponentStages(new PawnDropPawnStand));
  triple.push_back(new EvalComponentStages(new PawnDropPawnStandX));
  triple.push_back(new EvalComponentStages(new PawnDropPawnStandY));
  triple.push_back(new EvalComponentStages(new King25Effect2));
  triple.push_back(new EvalComponentStages(new King25EffectY2));
  triple.push_back(new EvalComponentStages(new KnightHeadOppPiecePawnOnStand));
  triple.push_back(new EvalComponentStages(new KingXBothBlocked));
  triple.push_back(new EvalComponentStages(new KingXBothBlockedY));
  triple.push_back(new EvalComponentStages(new KingRookBishop));
  triple.push_back(new EvalComponentStages(new PromotedMinorPiecesY));
  triple.push_back(new EvalComponentStages(new King25EffectSupported));
  triple.push_back(new EvalComponentStages(new King25EffectSupportedY));
  triple.push_back(new EvalComponentStages(new NonPawnAttackedKingRelatve));
  triple.push_back(new EvalComponentStages(new NonPawnAttackedPtype));
  triple.push_back(new EvalComponentStages(new PtypeCount));
  triple.push_back(new EvalComponentStages(new KingXBlocked3));
  triple.push_back(new EvalComponentStages(new KingXBlocked3Y));
  triple.push_back(new EvalComponentStages(new PtypeCountXY));
  triple.push_back(new EvalComponentStages(new PtypeCountXYAttack));
  triple.push_back(new EvalComponentStages(new LanceEffectPieceKingRelative));
  triple.push_back(new EvalComponentStages(new KingMobility));
  triple.push_back(new EvalComponentStages(new KingMobilitySum));
  triple.push_back(new EvalComponentStages(new PtypeYPawnY));
  triple.push_back(new EvalComponentStages(new GoldAndSilverNearKing));
  triple.push_back(new EvalComponentStages(new PtypeCombination));
  triple.push_back(new EvalComponentStages(new PieceStandCombinationBoth));
  triple.push_back(new EvalComponentStages(new King25BothSide));
  triple.push_back(new EvalComponentStages(new King25BothSideX));
  triple.push_back(new EvalComponentStages(new King25BothSideY));
  triple.push_back(new EvalComponentStages(new GoldAndSilverNearKingCombination));
  triple.push_back(new EvalComponentStages(new KingMobilityWithRook));
  triple.push_back(new EvalComponentStages(new KingMobilityWithBishop));
  triple.push_back(new EvalComponentStages(new NumPiecesBetweenBishopAndKingSelf));
  triple.push_back(new EvalComponentStages(new NumPiecesBetweenBishopAndKingOpp));
  triple.push_back(new EvalComponentStages(new NumPiecesBetweenBishopAndKingAll));
  triple.push_back(new EvalComponentStages(new King25Effect3));
  triple.push_back(new EvalComponentStages(new SilverHeadPawnKingRelative));
  addFinished();
}

gpsshogi::KOpenMidEnding::
~KOpenMidEnding()
{
}

/* ------------------------------------------------------------------------- */

gpsshogi::StableOpenMidEnding::
StableOpenMidEnding() : OpenMidEndingBase(false)
{
  flat.push_back(new PieceEvalComponent);
  flat.push_back(new PiecePair);
  flat.push_back(new King25Effect);
  flat.push_back(new King25EffectY);
  flat.push_back(new ProgressBonus2);
  flat.push_back(new ProgressBonusAttackDefense);
  flat.push_back(new ProgressBonusAttackDefenseAll);
  // 
  opening.push_back(new PieceStand);
  opening.push_back(new Pin);
  opening.push_back(new King25EffectEach);
  opening.push_back(new PawnDrop);
  opening.push_back(new PawnDrop(false));
  opening.push_back(new NoPawnOnStand);
  opening.push_back(new GoldRetreat);
  opening.push_back(new SilverRetreat);
  opening.push_back(new KnightAdvance);
  opening.push_back(new AllMajor);
  opening.push_back(new KingXBlocked);
  opening.push_back(new KingXBlockedY);
  opening.push_back(new AllGold);
  opening.push_back(new PtypeX);
  opening.push_back(new PtypeY);
  opening.push_back(new AnagumaEmpty);
  opening.push_back(new NonPawnPieceStand);
  opening.push_back(new King25Effect(false));
  opening.push_back(new King25EffectY(false));
  opening.push_back(new RookMobility);
  opening.push_back(new BishopMobility);
  opening.push_back(new LanceMobility);
  opening.push_back(new RookEffect);
  opening.push_back(new RookEffect(false));
  opening.push_back(new BishopEffect);
  opening.push_back(new BishopEffect(false));
  opening.push_back(new PawnAdvance);
  opening.push_back(new PawnDropY(false));
  opening.push_back(new PawnDropY);
  opening.push_back(new KnightCheck);
  // 
  midgame.push_back(new PieceStand);
  midgame.push_back(new Pin);
  midgame.push_back(new King25EffectEach);
  midgame.push_back(new PawnDrop);
  midgame.push_back(new PawnDrop(false));
  midgame.push_back(new NoPawnOnStand);
  midgame.push_back(new GoldRetreat);
  midgame.push_back(new SilverRetreat);
  midgame.push_back(new KnightAdvance);
  midgame.push_back(new AllMajor);
  midgame.push_back(new KingXBlocked);
  midgame.push_back(new KingXBlockedY);
  midgame.push_back(new AllGold);
  midgame.push_back(new PtypeX);
  midgame.push_back(new PtypeY);
  midgame.push_back(new AnagumaEmpty);
  midgame.push_back(new NonPawnPieceStand);
  midgame.push_back(new King25Effect(false));
  midgame.push_back(new King25EffectY(false));
  midgame.push_back(new RookMobility);
  midgame.push_back(new BishopMobility);
  midgame.push_back(new LanceMobility);
  midgame.push_back(new RookEffect);
  midgame.push_back(new RookEffect(false));
  midgame.push_back(new BishopEffect);
  midgame.push_back(new BishopEffect(false));
  midgame.push_back(new PawnAdvance);
  midgame.push_back(new PawnDropY(false));
  midgame.push_back(new PawnDropY);
  midgame.push_back(new KnightCheck);
  //
  endgame.push_back(new PieceStand);
  endgame.push_back(new Pin);
  endgame.push_back(new King25EffectEach);
  endgame.push_back(new PawnDrop);
  endgame.push_back(new PawnDrop(false));
  endgame.push_back(new NoPawnOnStand);
  endgame.push_back(new GoldRetreat);
  endgame.push_back(new SilverRetreat);
  endgame.push_back(new KnightAdvance);
  endgame.push_back(new AllMajor);
  endgame.push_back(new KingXBlocked);
  endgame.push_back(new KingXBlockedY);
  endgame.push_back(new AllGold);
  endgame.push_back(new PtypeX);
  endgame.push_back(new PtypeY);
  endgame.push_back(new AnagumaEmpty);
  endgame.push_back(new NonPawnPieceStand);
  endgame.push_back(new King25Effect(false));
  endgame.push_back(new King25EffectY(false));
  endgame.push_back(new RookMobility);
  endgame.push_back(new BishopMobility);
  endgame.push_back(new LanceMobility);
  endgame.push_back(new RookEffect);
  endgame.push_back(new RookEffect(false));
  endgame.push_back(new BishopEffect);
  endgame.push_back(new BishopEffect(false));
  endgame.push_back(new PawnAdvance);
  endgame.push_back(new PawnDropY(false));
  endgame.push_back(new PawnDropY);
  endgame.push_back(new KnightCheck);
  triple.push_back(new PieceKingRelativeStages);
  triple.push_back(new EvalComponentStages(new NonPawnPieceStandCombination));
  triple.push_back(new EvalComponentStages(new NonPawnPieceStandTurn));
  triple.push_back(new King25EffectEachXStages);
  triple.push_back(new King25EffectEachYStages);
  triple.push_back(new EvalComponentStages(new RookPawnY));
  triple.push_back(new RookEffectPieceStages);
  triple.push_back(new BishopEffectPieceStages);
  triple.push_back(new EvalComponentStages(new PieceStandY));
  triple.push_back(new EvalComponentStages(new RookEffectPieceKingRelative));
  triple.push_back(new EvalComponentStages(new BishopEffectPieceKingRelative));
  triple.push_back(new EvalComponentStages(new RookPawnYX));
  triple.push_back(new EvalComponentStages(new PawnPtypeOPtypeO));
  triple.push_back(new EvalComponentStages(new CanCheckNonPawnPieceStandCombination));
  triple.push_back(new EvalComponentStages(new PromotedMinorPieces));
  triple.push_back(new EvalComponentStages(new PieceKingRelativeNoSupport));
  triple.push_back(new EvalComponentStages(new NonPawnAttacked));
  triple.push_back(new PtypeYYStages);
  triple.push_back(new EvalComponentStages(new PawnPtypeOPtypeOY));
  triple.push_back(new EvalComponentStages(new PawnDropX));
  triple.push_back(new EvalComponentStages(new King3Pieces));
  triple.push_back(new EvalComponentStages(new King3PiecesXY));
  triple.push_back(new King25EffectEachXYStages);
  triple.push_back(new EvalComponentStages(new BishopHead));
  triple.push_back(new EvalComponentStages(new BishopHeadKingRelative));
  triple.push_back(new EvalComponentStages(new KnightCheckY));
  triple.push_back(new EvalComponentStages(new KnightHead));
  triple.push_back(new EvalComponentStages(new RookPromoteDefense));
  triple.push_back(new EvalComponentStages(new PawnDropPawnStand));
  triple.push_back(new EvalComponentStages(new PawnDropPawnStandX));
  triple.push_back(new EvalComponentStages(new PawnDropPawnStandY));
  triple.push_back(new EvalComponentStages(new King25Effect2));
  triple.push_back(new EvalComponentStages(new King25EffectY2));
  triple.push_back(new EvalComponentStages(new KnightHeadOppPiecePawnOnStand));
  triple.push_back(new EvalComponentStages(new KingXBothBlocked));
  triple.push_back(new EvalComponentStages(new KingXBothBlockedY));
  triple.push_back(new EvalComponentStages(new KingRookBishop));
  triple.push_back(new EvalComponentStages(new PromotedMinorPiecesY));
  triple.push_back(new EvalComponentStages(new King25EffectSupported));
  triple.push_back(new EvalComponentStages(new King25EffectSupportedY));
  triple.push_back(new EvalComponentStages(new NonPawnAttackedKingRelatve));
  triple.push_back(new EvalComponentStages(new NonPawnAttackedPtype));
  triple.push_back(new EvalComponentStages(new PtypeCount));
  triple.push_back(new EvalComponentStages(new KingXBlocked3));
  triple.push_back(new EvalComponentStages(new KingXBlocked3Y));
  triple.push_back(new EvalComponentStages(new PtypeCountXY));
  triple.push_back(new EvalComponentStages(new PtypeCountXYAttack));
  triple.push_back(new EvalComponentStages(new LanceEffectPieceKingRelative));
  triple.push_back(new EvalComponentStages(new KingMobility));
  triple.push_back(new EvalComponentStages(new KingMobilitySum));
  triple.push_back(new EvalComponentStages(new PtypeYPawnY));
  triple.push_back(new EvalComponentStages(new GoldAndSilverNearKing));
  triple.push_back(new EvalComponentStages(new PtypeCombination));
  triple.push_back(new EvalComponentStages(new PieceStandCombinationBoth));
  triple.push_back(new EvalComponentStages(new King25BothSide));
  triple.push_back(new EvalComponentStages(new King25BothSideX));
  triple.push_back(new EvalComponentStages(new King25BothSideY));
  triple.push_back(new EvalComponentStages(new GoldAndSilverNearKingCombination));
  triple.push_back(new EvalComponentStages(new KingMobilityWithRook));
  triple.push_back(new EvalComponentStages(new KingMobilityWithBishop));
  triple.push_back(new EvalComponentStages(new NumPiecesBetweenBishopAndKingSelf));
  triple.push_back(new EvalComponentStages(new NumPiecesBetweenBishopAndKingOpp));
  triple.push_back(new EvalComponentStages(new NumPiecesBetweenBishopAndKingAll));
  triple.push_back(new EvalComponentStages(new King25Effect3));
  triple.push_back(new EvalComponentStages(new SilverHeadPawnKingRelative));
  addFinished();
}

gpsshogi::StableOpenMidEnding::
~StableOpenMidEnding()
{
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:

