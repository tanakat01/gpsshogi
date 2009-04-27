/* openMid2Ending.cc
 */
#include "eval/openMid2Ending.h"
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
OpenMid2EndingBase::OpenMid2EndingBase(bool p)
  : progress_max_16(p)
{
  assert(osl::progress::experimental::TestProgress::initialized());
}

gpsshogi::
OpenMid2EndingBase::~OpenMid2EndingBase()
{
}

void gpsshogi::
OpenMid2EndingBase::addFinished()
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
  for (size_t i = 0; i < midgame2.size(); ++i)
  {
    dim += midgame2[i].dimension();
    max_active += midgame2[i].maxActive();
  }
  for (size_t i = 0; i < endgame.size(); ++i)
  {
    dim += endgame[i].dimension();
    max_active += endgame[i].maxActive();
  }
  for (size_t i = 0; i < quadruple.size(); ++i)
  {
    dim += quadruple[i].dimension();
    max_active += quadruple[i].maxActive();
  }
}

int gpsshogi::OpenMid2EndingBase::progressMax() const
{
  if (progress_max_16)
    return 16;
  return osl::progress::experimental::TestProgress::maxProgress();
}


int gpsshogi::OpenMid2EndingBase::progress(const NumEffectState &state) const
{
  osl::progress::experimental::TestProgress progress(state);
  return this->progress(progress.progress());
}

int gpsshogi::OpenMid2EndingBase::progress(int progress_value) const
{
  if (progress_max_16)
    return progress_value*16/(1+progress::experimental::TestProgress::maxProgress()); // [0:15]
  return progress_value;
}

size_t gpsshogi::
OpenMid2EndingBase::maxActive() const
{
  return max_active;
}

class gpsshogi::OpenMid2EndingBase::Stack : public EvalValueStack
{
  const OpenMid2EndingBase *eval;
  enum { OthersLimit = 64 };
  struct Entry
  {
    int sum;
    progress::experimental::TestProgress progress;
    CArray<int,OthersLimit> flat;
    CArray<int,OthersLimit> opening;
    CArray<int,OthersLimit> midgame;
    CArray<int,OthersLimit> midgame2;
    CArray<int,OthersLimit> endgame;
    CArray<bool,4> stage_valid;
    CArray<CArray<int,4>,OthersLimit> quadruple;
    Entry() : sum(0), progress(NumEffectState()) {}
  };
  osl::stack<Entry> values;
public:  
  Stack(OpenMid2EndingBase *ev, const NumEffectState& state) : eval(ev) { 
    assert((int)eval->flat.size() <= OthersLimit);
    assert((int)eval->opening.size() <= OthersLimit);
    assert((int)eval->midgame.size() <= OthersLimit);
    assert((int)eval->midgame2.size() <= OthersLimit);
    assert((int)eval->endgame.size() <= OthersLimit);
    assert((int)eval->quadruple.size() <= OthersLimit);
    Entry e;
    e.sum = 0;
    e.progress = progress::experimental::TestProgress(state);
    const int progress = eval->progress(e.progress.progress()), progress_max = ev->progressMax();
    const int c0 = progress_max/3, c1 = c0*2, w2 = progress_max - c1;
    e.stage_valid.fill(false);
    for (size_t i=0; i<eval->flat.size(); ++i)
      e.flat[i] = eval->flat[i].eval(state);
    if (progress < c0) {
      e.stage_valid[0] = true;
      for (size_t i=0; i<eval->opening.size(); ++i)
	e.opening[i] = eval->opening[i].eval(state);
    }
    if (progress > 0 && progress < c1) {
      e.stage_valid[1] = true;
      for (size_t i=0; i<eval->midgame.size(); ++i)
	e.midgame[i] = eval->midgame[i].eval(state);
    }
    if (progress > c0) {
      e.stage_valid[2] = true;
      for (size_t i=0; i<eval->midgame2.size(); ++i)
	e.midgame2[i] = eval->midgame2[i].eval(state);
    }
    if (progress > c1) {
      e.stage_valid[3] = true;
      for (size_t i=0; i<eval->endgame.size(); ++i)
	e.endgame[i] = eval->endgame[i].eval(state);
    }
    for (size_t i=0; i<eval->quadruple.size(); ++i)
      e.quadruple[i] = eval->quadruple[i].evalQuad(state);
    makeSum(e, progress, progress_max, c0, c1, w2);
    values.push(e);
  }
  void makeSum(Entry& e, int progress, int progress_max, int c0, int c1, int w2)
  {
    int c0_c = c0, w2_c = w2;
    if (! eval->progress_max_16) {
      assert(c0 == w2);
      c0_c = 1;
      w2_c = 1;
    }
    // sum
    e.sum = 0;
    for (size_t i=0; i<eval->flat.size(); ++i)
      e.sum += e.flat[i] * c0*w2_c;
    if (progress < c0) {
      const int scale = w2_c * (c0 - progress);
      for (size_t i=0; i<eval->opening.size(); ++i)
	e.sum += e.opening[i] * scale;
      for (size_t i=0; i<eval->quadruple.size(); ++i)
	e.sum += e.quadruple[i][0] * scale;
    }
    if (progress > 0 && progress < c1) {
      const int scale = (progress < c0) ? (w2_c * progress) : (w2_c * (c1 - progress));
      for (size_t i=0; i<eval->midgame.size(); ++i)
	e.sum += e.midgame[i] * scale;
      for (size_t i=0; i<eval->quadruple.size(); ++i)
	e.sum += e.quadruple[i][1] * scale;
    }
    if (progress > c0) {
      const int scale = (progress < c1) ? (w2_c * (progress-c0)) : (c0_c * (progress_max - progress));
      for (size_t i=0; i<eval->midgame2.size(); ++i)
	e.sum += e.midgame2[i] * scale;
      for (size_t i=0; i<eval->quadruple.size(); ++i)
	e.sum += e.quadruple[i][2] * scale;
    }
    if (progress > c1) {
      const int scale = c0_c * (progress - c1);
      for (size_t i=0; i<eval->endgame.size(); ++i)
	e.sum += e.endgame[i] * scale;
      for (size_t i=0; i<eval->quadruple.size(); ++i)
	e.sum += e.quadruple[i][3] * scale;
    }
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.sum = 0;
    e.progress.update(new_state, moved);
    const int progress = eval->progress(e.progress.progress()), progress_max = eval->progressMax();
    const int c0 = progress_max/3, c1 = c0*2, w2 = progress_max - c1;
    for (size_t i=0; i<eval->flat.size(); ++i)
    {
      if (const ProgressBonus2 *p = dynamic_cast<const ProgressBonus2*>(&(eval->flat[i])))
	e.flat[i] = p->eval(e.progress.progress16(BLACK), e.progress.progress16(WHITE));
      else
	e.flat[i] = eval->flat[i].evalWithUpdate(new_state, moved, e.flat[i]);
    }

    if (progress < c0) {
      if (e.stage_valid[0]) 
      {
	for (size_t i=0; i<eval->opening.size(); ++i)
	  e.opening[i] = eval->opening[i].evalWithUpdate(new_state, moved, e.opening[i]);
      }
      else 
      {
	for (size_t i=0; i<eval->opening.size(); ++i)
	  e.opening[i] = eval->opening[i].eval(new_state);
	e.stage_valid[0] = true;
      }
    } else {
      e.stage_valid[0] = false;
    }
    if (progress > 0 && progress < c1) {
      if (e.stage_valid[1]) 
      {
	for (size_t i=0; i<eval->midgame.size(); ++i)
	  e.midgame[i] = eval->midgame[i].evalWithUpdate(new_state, moved, e.midgame[i]);
      }
      else 
      {
	for (size_t i=0; i<eval->midgame.size(); ++i)
	  e.midgame[i] = eval->midgame[i].eval(new_state);
	e.stage_valid[1] = true;
      }
    } else {
      e.stage_valid[1] = false;
    }
    if (progress > c0) {
      if (e.stage_valid[2]) 
      {
	for (size_t i=0; i<eval->midgame2.size(); ++i)
	  e.midgame2[i] = eval->midgame2[i].evalWithUpdate(new_state, moved, e.midgame2[i]);
      }
      else 
      {
	for (size_t i=0; i<eval->midgame2.size(); ++i)
	  e.midgame2[i] = eval->midgame2[i].eval(new_state);
	e.stage_valid[2] = true;
      }
    } else {
      e.stage_valid[2] = false;
    }
    if (progress > c1) {
      if (e.stage_valid[3]) 
      {
	for (size_t i=0; i<eval->endgame.size(); ++i)
	  e.endgame[i] = eval->endgame[i].evalWithUpdate(new_state, moved, e.endgame[i]);
      }
      else 
      {
	for (size_t i=0; i<eval->endgame.size(); ++i)
	  e.endgame[i] = eval->endgame[i].eval(new_state);
	e.stage_valid[3] = true;
      }
    } else {
	e.stage_valid[3] = false;
    }

    for (size_t i=0; i<eval->quadruple.size(); ++i)
      e.quadruple[i] = eval->quadruple[i].evalWithUpdateQuad(new_state, moved, e.quadruple[i]);
    // sum
    makeSum(e, progress, progress_max, c0, c1, w2);
    values.push(e);
  }
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top().sum; }
};

gpsshogi::EvalValueStack * gpsshogi::
OpenMid2EndingBase::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
OpenMid2EndingBase::pawnValue() const
{
  return 128.0 * progressMax();
}

int gpsshogi::
OpenMid2EndingBase::progressIndependentValue(const NumEffectState& state) const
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
OpenMid2EndingBase::openingValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<opening.size(); ++i)
    sum += opening[i].eval(state);
  for (size_t i = 0; i < quadruple.size(); ++i)
    sum += quadruple[i].evalQuad(state)[0];
  return sum;
}
int gpsshogi::
OpenMid2EndingBase::midgameValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<midgame.size(); ++i)
    sum += midgame[i].eval(state);
  for (size_t i = 0; i < quadruple.size(); ++i)
    sum += quadruple[i].evalQuad(state)[1];
  return sum;
}
int gpsshogi::
OpenMid2EndingBase::midgame2Value(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<midgame2.size(); ++i)
    sum += midgame2[i].eval(state);
  for (size_t i = 0; i < quadruple.size(); ++i)
    sum += quadruple[i].evalQuad(state)[2];
  return sum;
}
int gpsshogi::
OpenMid2EndingBase::endgameValue(const NumEffectState& state) const
{
  int sum = 0;
  for (size_t i=0; i<endgame.size(); ++i)
    sum += endgame[i].eval(state);
  for (size_t i = 0; i < quadruple.size(); ++i)
    sum += quadruple[i].evalQuad(state)[3];
  return sum;
}

int gpsshogi::
OpenMid2EndingBase::eval(const NumEffectState& state) const
{
  const int progress_max = progressMax(), c0 = progress_max/3, c1 = c0*2, w2 = progress_max - c1;
  const int progress = this->progress(state);
  int c0_c = c0, w2_c = w2;
  if (! progress_max_16) {
    c0_c = w2_c = 1;
    assert(c0 == w2);
  }
  int sum = progressIndependentValue(state) * c0_c * w2;
  if (progress < c0) 
  {
    sum += openingValue(state) * w2_c * (c0 - progress);
    sum += midgameValue(state) * w2_c * progress;
  }
  else if (progress < c1) 
  {
    sum += midgameValue(state)  * w2_c * (c1 - progress);
    sum += midgame2Value(state) * w2_c * (progress-c0);
  }
  else 
  {
    sum += midgame2Value(state) * c0_c * (progress_max - progress);
    sum += endgameValue(state)  * c0_c * (progress - c1);
  }
  return sum;
}

bool gpsshogi::
OpenMid2EndingBase::load(const char *filename)
{
  boost::scoped_array<double> values(new double[dimension()]);
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  setWeight(&values[0]);
  return is;
}

void gpsshogi::
OpenMid2EndingBase::save(const char *filename) const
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
  for (size_t i=0; i<midgame2.size(); ++i) {
    for (size_t j=0; j<midgame2[i].dimension(); ++j)
      os << midgame2[i].value(j) << std::endl;
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    for (size_t j=0; j<endgame[i].dimension(); ++j)
      os << endgame[i].value(j) << std::endl;
  }
  for (size_t i=0; i<quadruple.size(); ++i) {
    for (size_t j=0; j<quadruple[i].dimension(); ++j)
      os << quadruple[i].value(j) << std::endl;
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
    os << "#* midgame2" << std::endl;
    for (size_t i=0; i<midgame2.size(); ++i) 
      os << midgame2[i].name() << " " << midgame2[i].dimension() << std::endl;
    os << "#* endgame" << std::endl;
    for (size_t i=0; i<endgame.size(); ++i) 
      os << endgame[i].name() << " " << endgame[i].dimension() << std::endl;
    os << "#* quadruple" << std::endl;
    for (size_t i=0; i<quadruple.size(); ++i) 
      os << quadruple[i].name() << " " << quadruple[i].dimension() << std::endl;
  }
}

void gpsshogi::
OpenMid2EndingBase::setWeight(const double *w)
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
  for (size_t i=0; i<midgame2.size(); ++i) {
    midgame2[i].setWeightScale(&w[0]+dim, pawn);
    dim += midgame2[i].dimension();
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    endgame[i].setWeightScale(&w[0]+dim, pawn);
    dim += endgame[i].dimension();
  }
  for (size_t i=0; i<quadruple.size(); ++i) {
    quadruple[i].setWeightScale(&w[0]+dim, pawn);
    dim += quadruple[i].dimension();
  }
}

void gpsshogi::
OpenMid2EndingBase::saveWeight(double *w) const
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
  for (size_t i=0; i<midgame2.size(); ++i) {
    midgame2[i].saveWeight(&w[0]+dim);
    dim += midgame2[i].dimension();
  }
  for (size_t i=0; i<endgame.size(); ++i) {
    endgame[i].saveWeight(&w[0]+dim);
    dim += endgame[i].dimension();
  }
  for (size_t i=0; i<quadruple.size(); ++i) {
    quadruple[i].saveWeight(&w[0]+dim);
    dim += quadruple[i].dimension();
  }
}

void gpsshogi::
OpenMid2EndingBase::features(const NumEffectState& state, double& value,
			       vector<std::pair<int, double> >& out,
			       int offset) const
{
  const int progress_max = progressMax();
  const int c0 = progress_max/3, c1 = c0*2, w2 = progress_max - c1;
  const int progress = this->progress(state);
  value = 0.0;
  int dim = 0;
  for (size_t i=0; i<flat.size(); ++i) {
    double his_value = 0.0;
    flat[i].features(state, his_value, out, offset+dim);
    value += his_value * c0 * w2;
    dim += flat[i].dimension();
  }
  size_t start = out.size();
  for (size_t i = 0; i < start; ++i) {
    out[i].second *= c0*w2;
  }
  start = out.size();
  for (size_t i=0; i<opening.size(); ++i) {
    if (progress < c0) {
      double his_value = 0.0;
      opening[i].features(state, his_value, out, offset+dim);
      value += his_value * w2*(c0 - progress);
    }
    dim += opening[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= w2*(c0 - progress);
  }
  start = out.size();
  const int scale = (progress < c0) ? (w2*progress) : (w2*(c1 - progress));
  for (size_t i=0; i<midgame.size(); ++i) {
    if (progress > 0 && progress < c1) {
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
  const int scale2 = (progress < c1) ? (w2*(progress-c0)) : (c0*(progress_max - progress));
  for (size_t i=0; i<midgame2.size(); ++i) {
    if (progress > c0 && progress < progress_max) {
      double his_value = 0.0;
      midgame2[i].features(state, his_value, out, offset+dim);
      value += his_value * scale2;
    }
    dim += midgame2[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= scale2;
  }
  start = out.size();
  for (size_t i=0; i<endgame.size(); ++i) {
    if (progress > c1) {
      double his_value = 0.0;
      endgame[i].features(state, his_value, out, offset+dim);
      value += his_value * c0*(progress-c1);
    }
    dim += endgame[i].dimension();
  }
  for (size_t i = start; i < out.size(); ++i) {
    out[i].second *= c0*(progress-c1);
  }
  start = out.size();
  for (size_t i=0; i<quadruple.size(); ++i) {
    CArray<double, 4> his_value;
    quadruple[i].featuresQuad(state, his_value, out, offset+dim,
			      progress, progress_max);
    if (progress < c0) 
    {
      value += his_value[0] * w2*(c0 - progress);
      value += his_value[1] * w2*progress;
    }
    else if (progress < c1) 
    {
      value += his_value[1] * w2*(c1 - progress);
      value += his_value[2] * w2*(progress - c0);
    }
    else 
    {
      value += his_value[2] * c0*(progress_max - progress);
      value += his_value[3] * c0*(progress - c1);
    }
    dim += quadruple[i].dimension();
  }
  assert(out.size() <= maxActive());
}

void gpsshogi::
OpenMid2EndingBase::showSummary(std::ostream& os) const
{
  for (size_t i=0; i<flat.size(); ++i)
    flat[i].showSummary(os);
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].showSummary(os);
  for (size_t i=0; i<midgame.size(); ++i)
    midgame[i].showSummary(os);
  for (size_t i=0; i<midgame2.size(); ++i)
    midgame2[i].showSummary(os);
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].showSummary(os);
  for (size_t i=0; i<quadruple.size(); ++i)
    quadruple[i].showSummary(os);
}

void gpsshogi::
OpenMid2EndingBase::showAll(std::ostream& os) const
{
  for (size_t i=0; i<flat.size(); ++i)
    flat[i].showAll(os);
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].showAll(os);
  for (size_t i=0; i<midgame.size(); ++i)
    midgame[i].showAll(os);
  for (size_t i=0; i<midgame2.size(); ++i)
    midgame2[i].showAll(os);
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].showAll(os);
  for (size_t i=0; i<quadruple.size(); ++i)
    quadruple[i].showAll(os);
}

void gpsshogi::
OpenMid2EndingBase::setRandom()
{
  for (size_t i=0; i<flat.size(); ++i)
    flat[i].setRandom();
  for (size_t i=0; i<opening.size(); ++i)
    opening[i].setRandom();
  for (size_t i=0; i<midgame.size(); ++i)
    midgame[i].setRandom();
  for (size_t i=0; i<midgame2.size(); ++i)
    midgame2[i].setRandom();
  for (size_t i=0; i<endgame.size(); ++i)
    endgame[i].setRandom();
  for (size_t i=0; i<quadruple.size(); ++i)
    quadruple[i].setRandom();
}

int gpsshogi::
OpenMid2EndingBase::pieceValue(const NumEffectState& state, Piece p) const
{
  int sum = 0;
  for (size_t i=0; i<flat.size(); ++i)
    sum += flat[i].pieceValue(state, p);
  for (size_t i=0; i<opening.size(); ++i)
    sum += opening[i].pieceValue(state, p);
  for (size_t i=0; i<midgame.size(); ++i)
    sum += midgame[i].pieceValue(state, p);
  for (size_t i=0; i<midgame2.size(); ++i)
    sum += midgame2[i].pieceValue(state, p);
  for (size_t i=0; i<endgame.size(); ++i)
    sum += endgame[i].pieceValue(state, p);
  for (size_t i=0; i<quadruple.size(); ++i)
    sum += quadruple[i].pieceValue(state, p);
  return sum;
}

bool gpsshogi::
OpenMid2EndingBase::hasPieceValue() const
{
  return true;
}

void gpsshogi::
OpenMid2EndingBase::showEvalSummary(const NumEffectState& state) const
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

gpsshogi::OpenMid2EndingForTest::
OpenMid2EndingForTest(int richness) : OpenMid2EndingBase(true)
{
  flat.push_back(new PieceEvalComponent);
  if (richness > 0) 
  {
    midgame.push_back(new PieceEvalComponent);
    midgame2.push_back(new PieceEvalComponent);
    endgame.push_back(new PieceEvalComponent);
  }
  addFinished();
}

gpsshogi::OpenMid2EndingForTest::
~OpenMid2EndingForTest()
{
}

/* ------------------------------------------------------------------------- */

gpsshogi::KOpenMid2Ending::
KOpenMid2Ending() : OpenMid2EndingBase(true)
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
  midgame2.push_back(new PieceStand);
  midgame2.push_back(new Pin);
  midgame2.push_back(new King25EffectEach);
  midgame2.push_back(new PawnDrop);
  midgame2.push_back(new PawnDrop(false));
  midgame2.push_back(new NoPawnOnStand);
  midgame2.push_back(new GoldRetreat);
  midgame2.push_back(new SilverRetreat);
  midgame2.push_back(new KnightAdvance);
  midgame2.push_back(new AllMajor);
  midgame2.push_back(new KingXBlocked);
  midgame2.push_back(new KingXBlockedY);
  midgame2.push_back(new AllGold);
  midgame2.push_back(new PtypeX);
  midgame2.push_back(new PtypeY);
  midgame2.push_back(new AnagumaEmpty);
  midgame2.push_back(new NonPawnPieceStand);
  midgame2.push_back(new King25Effect(false));
  midgame2.push_back(new King25EffectY(false));
  midgame2.push_back(new RookMobility);
  midgame2.push_back(new BishopMobility);
  midgame2.push_back(new LanceMobility);
  midgame2.push_back(new RookEffect);
  midgame2.push_back(new RookEffect(false));
  midgame2.push_back(new BishopEffect);
  midgame2.push_back(new BishopEffect(false));
  midgame2.push_back(new PawnAdvance);
  midgame2.push_back(new PawnDropY(false));
  midgame2.push_back(new PawnDropY);
  midgame2.push_back(new KnightCheck);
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
  quadruple.push_back(new PieceKingRelativeQuad);
  quadruple.push_back(new EvalComponentQuad(new NonPawnPieceStandCombination));
  quadruple.push_back(new EvalComponentQuad(new NonPawnPieceStandTurn));
  quadruple.push_back(new King25EffectEachXQuad);
  quadruple.push_back(new King25EffectEachYQuad);
  quadruple.push_back(new EvalComponentQuad(new RookPawnY));
  quadruple.push_back(new RookEffectPieceQuad);
  quadruple.push_back(new BishopEffectPieceQuad);
  quadruple.push_back(new EvalComponentQuad(new PieceStandY));
  quadruple.push_back(new EvalComponentQuad(new RookEffectPieceKingRelative));
  quadruple.push_back(new EvalComponentQuad(new BishopEffectPieceKingRelative));
  quadruple.push_back(new EvalComponentQuad(new RookPawnYX));
  quadruple.push_back(new EvalComponentQuad(new PawnPtypeOPtypeO));
  quadruple.push_back(new EvalComponentQuad(new CanCheckNonPawnPieceStandCombination));
  quadruple.push_back(new EvalComponentQuad(new PromotedMinorPieces));
  quadruple.push_back(new EvalComponentQuad(new PieceKingRelativeNoSupport));
  quadruple.push_back(new EvalComponentQuad(new NonPawnAttacked));
  quadruple.push_back(new PtypeYYQuad);
  quadruple.push_back(new EvalComponentQuad(new PawnPtypeOPtypeOY));
  quadruple.push_back(new EvalComponentQuad(new PawnDropX));
  quadruple.push_back(new EvalComponentQuad(new King3Pieces));
  quadruple.push_back(new EvalComponentQuad(new King3PiecesXY));
  quadruple.push_back(new King25EffectEachXYQuad);
  quadruple.push_back(new EvalComponentQuad(new BishopHead));
  quadruple.push_back(new EvalComponentQuad(new BishopHeadKingRelative));
  quadruple.push_back(new EvalComponentQuad(new KnightCheckY));
  quadruple.push_back(new EvalComponentQuad(new KnightHead));
  quadruple.push_back(new EvalComponentQuad(new RookPromoteDefense));
  quadruple.push_back(new EvalComponentQuad(new PawnDropPawnStand));
  quadruple.push_back(new EvalComponentQuad(new PawnDropPawnStandX));
  quadruple.push_back(new EvalComponentQuad(new PawnDropPawnStandY));
  quadruple.push_back(new EvalComponentQuad(new King25Effect2));
  quadruple.push_back(new EvalComponentQuad(new King25EffectY2));
  quadruple.push_back(new EvalComponentQuad(new KnightHeadOppPiecePawnOnStand));
  quadruple.push_back(new EvalComponentQuad(new KingXBothBlocked));
  quadruple.push_back(new EvalComponentQuad(new KingXBothBlockedY));
  quadruple.push_back(new EvalComponentQuad(new KingRookBishop));
  quadruple.push_back(new EvalComponentQuad(new PromotedMinorPiecesY));
  quadruple.push_back(new EvalComponentQuad(new King25EffectSupported));
  quadruple.push_back(new EvalComponentQuad(new King25EffectSupportedY));
  quadruple.push_back(new EvalComponentQuad(new NonPawnAttackedKingRelatve));
  quadruple.push_back(new EvalComponentQuad(new NonPawnAttackedPtype));
  quadruple.push_back(new EvalComponentQuad(new PtypeCount));
  quadruple.push_back(new EvalComponentQuad(new KingXBlocked3));
  quadruple.push_back(new EvalComponentQuad(new KingXBlocked3Y));
  quadruple.push_back(new EvalComponentQuad(new PtypeCountXY));
  quadruple.push_back(new EvalComponentQuad(new PtypeCountXYAttack));
  quadruple.push_back(new EvalComponentQuad(new LanceEffectPieceKingRelative));
  quadruple.push_back(new EvalComponentQuad(new KingMobility));
  quadruple.push_back(new EvalComponentQuad(new KingMobilitySum));
  quadruple.push_back(new EvalComponentQuad(new PtypeYPawnY));
  quadruple.push_back(new EvalComponentQuad(new GoldAndSilverNearKing));
  quadruple.push_back(new EvalComponentQuad(new PtypeCombination));
  quadruple.push_back(new EvalComponentQuad(new PieceStandCombinationBoth));
  addFinished();
}

gpsshogi::KOpenMid2Ending::
~KOpenMid2Ending()
{
}

/* ------------------------------------------------------------------------- */

gpsshogi::StableOpenMid2Ending::
StableOpenMid2Ending() : OpenMid2EndingBase(false)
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
  midgame2.push_back(new PieceStand);
  midgame2.push_back(new Pin);
  midgame2.push_back(new King25EffectEach);
  midgame2.push_back(new PawnDrop);
  midgame2.push_back(new PawnDrop(false));
  midgame2.push_back(new NoPawnOnStand);
  midgame2.push_back(new GoldRetreat);
  midgame2.push_back(new SilverRetreat);
  midgame2.push_back(new KnightAdvance);
  midgame2.push_back(new AllMajor);
  midgame2.push_back(new KingXBlocked);
  midgame2.push_back(new KingXBlockedY);
  midgame2.push_back(new AllGold);
  midgame2.push_back(new PtypeX);
  midgame2.push_back(new PtypeY);
  midgame2.push_back(new AnagumaEmpty);
  midgame2.push_back(new NonPawnPieceStand);
  midgame2.push_back(new King25Effect(false));
  midgame2.push_back(new King25EffectY(false));
  midgame2.push_back(new RookMobility);
  midgame2.push_back(new BishopMobility);
  midgame2.push_back(new LanceMobility);
  midgame2.push_back(new RookEffect);
  midgame2.push_back(new RookEffect(false));
  midgame2.push_back(new BishopEffect);
  midgame2.push_back(new BishopEffect(false));
  midgame2.push_back(new PawnAdvance);
  midgame2.push_back(new PawnDropY(false));
  midgame2.push_back(new PawnDropY);
  midgame2.push_back(new KnightCheck);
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
  quadruple.push_back(new PieceKingRelativeQuad);
  quadruple.push_back(new EvalComponentQuad(new NonPawnPieceStandCombination));
  quadruple.push_back(new EvalComponentQuad(new NonPawnPieceStandTurn));
  quadruple.push_back(new King25EffectEachXQuad);
  quadruple.push_back(new King25EffectEachYQuad);
  quadruple.push_back(new EvalComponentQuad(new RookPawnY));
  quadruple.push_back(new RookEffectPieceQuad);
  quadruple.push_back(new BishopEffectPieceQuad);
  quadruple.push_back(new EvalComponentQuad(new PieceStandY));
  quadruple.push_back(new EvalComponentQuad(new RookEffectPieceKingRelative));
  quadruple.push_back(new EvalComponentQuad(new BishopEffectPieceKingRelative));
  quadruple.push_back(new EvalComponentQuad(new RookPawnYX));
  quadruple.push_back(new EvalComponentQuad(new PawnPtypeOPtypeO));
  quadruple.push_back(new EvalComponentQuad(new CanCheckNonPawnPieceStandCombination));
  quadruple.push_back(new EvalComponentQuad(new PromotedMinorPieces));
  quadruple.push_back(new EvalComponentQuad(new PieceKingRelativeNoSupport));
  quadruple.push_back(new EvalComponentQuad(new NonPawnAttacked));
  quadruple.push_back(new PtypeYYQuad);
  quadruple.push_back(new EvalComponentQuad(new PawnPtypeOPtypeOY));
  quadruple.push_back(new EvalComponentQuad(new PawnDropX));
  quadruple.push_back(new EvalComponentQuad(new King3Pieces));
  quadruple.push_back(new EvalComponentQuad(new King3PiecesXY));
  quadruple.push_back(new King25EffectEachXYQuad);
  quadruple.push_back(new EvalComponentQuad(new BishopHead));
  quadruple.push_back(new EvalComponentQuad(new BishopHeadKingRelative));
  quadruple.push_back(new EvalComponentQuad(new KnightCheckY));
  quadruple.push_back(new EvalComponentQuad(new KnightHead));
  quadruple.push_back(new EvalComponentQuad(new RookPromoteDefense));
  quadruple.push_back(new EvalComponentQuad(new PawnDropPawnStand));
  quadruple.push_back(new EvalComponentQuad(new PawnDropPawnStandX));
  quadruple.push_back(new EvalComponentQuad(new PawnDropPawnStandY));
  quadruple.push_back(new EvalComponentQuad(new King25Effect2));
  quadruple.push_back(new EvalComponentQuad(new King25EffectY2));
  quadruple.push_back(new EvalComponentQuad(new KnightHeadOppPiecePawnOnStand));
  quadruple.push_back(new EvalComponentQuad(new KingXBothBlocked));
  quadruple.push_back(new EvalComponentQuad(new KingXBothBlockedY));
  quadruple.push_back(new EvalComponentQuad(new KingRookBishop));
  quadruple.push_back(new EvalComponentQuad(new PromotedMinorPiecesY));
  quadruple.push_back(new EvalComponentQuad(new King25EffectSupported));
  quadruple.push_back(new EvalComponentQuad(new King25EffectSupportedY));
  quadruple.push_back(new EvalComponentQuad(new NonPawnAttackedKingRelatve));
  quadruple.push_back(new EvalComponentQuad(new NonPawnAttackedPtype));
  quadruple.push_back(new EvalComponentQuad(new PtypeCount));
  quadruple.push_back(new EvalComponentQuad(new KingXBlocked3));
  quadruple.push_back(new EvalComponentQuad(new KingXBlocked3Y));
  quadruple.push_back(new EvalComponentQuad(new PtypeCountXY));
  quadruple.push_back(new EvalComponentQuad(new PtypeCountXYAttack));
  quadruple.push_back(new EvalComponentQuad(new LanceEffectPieceKingRelative));
  quadruple.push_back(new EvalComponentQuad(new KingMobility));
  quadruple.push_back(new EvalComponentQuad(new KingMobilitySum));
  quadruple.push_back(new EvalComponentQuad(new PtypeYPawnY));
  quadruple.push_back(new EvalComponentQuad(new GoldAndSilverNearKing));
  quadruple.push_back(new EvalComponentQuad(new PtypeCombination));
  quadruple.push_back(new EvalComponentQuad(new PieceStandCombinationBoth));
  addFinished();
}

gpsshogi::StableOpenMid2Ending::
~StableOpenMid2Ending()
{
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:

