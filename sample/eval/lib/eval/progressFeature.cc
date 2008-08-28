/* progressFeature.cc
 */
#include "eval/progressFeature.h"
#include "osl/eval/experimental/testEval.h"
#include "osl/stl/stack.h"
#include "osl/progress/effect5x3.h"
#include <functional>
#include <numeric>
#include <fstream>
#include <iostream>
#include <cmath>

typedef osl::eval::experimental::TestEval test_eval_t;

gpsshogi::
ProgressFeatureBase::ProgressFeatureBase()
  : max_progress(16)
{
  static bool initialized = false;
  if (! initialized) {
    test_eval_t::setUp();
    initialized = true;
  }
}

gpsshogi::
ProgressFeatureBase::~ProgressFeatureBase()
{
}

void gpsshogi::
ProgressFeatureBase::addFinished()
{
  dim = max_active = 0;
  for (size_t i = 0; i < all.size(); ++i)
  {
    dim += all[i].dimension();
    max_active += all[i].maxActive();
  }
  // for max_progress
  ++dim;
  ++max_active;
}

size_t gpsshogi::
ProgressFeatureBase::maxActive() const
{
  return max_active;
}

class gpsshogi::ProgressFeatureBase::Stack : public EvalValueStack
{
  const ProgressFeatureBase *eval;
  enum { OthersLimit = 16 };
  struct Entry
  {
    test_eval_t test_eval;
    int eval_value;
    CArray<int,OthersLimit> all;
    explicit Entry(const NumEffectState& state=NumEffectState(SimpleState(HIRATE))) 
      : test_eval(state), eval_value(0) 
    {
    }
  };
  osl::stack<Entry> values;
public:  
  Stack(ProgressFeatureBase *ev, const NumEffectState& state) : eval(ev) { 
    assert((int)eval->all.size() <= OthersLimit);
    Entry e(state);
    int progress = 0;
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] = eval->all[i].eval(state);
      progress += e.all[i];
    }
    int max = eval->maxProgress();
    e.eval_value = e.test_eval.progressIndependentValue()*max
      + e.test_eval.openingValue()*(max - progress)
      + e.test_eval.endgameValue()*progress;
    values.push(e);
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.test_eval.update(new_state, moved);
    int progress = 0;
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] =
	eval->all[i].evalWithUpdate(new_state, moved, e.all[i]);
      progress += e.all[i];
    }
    int max = eval->maxProgress();
    e.eval_value = e.test_eval.progressIndependentValue()*max
      + e.test_eval.openingValue()*(max - progress)
      + e.test_eval.endgameValue()*progress;    
    values.push(e);
  }
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top().eval_value; }
};

gpsshogi::EvalValueStack * gpsshogi::
ProgressFeatureBase::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
ProgressFeatureBase::pawnValue() const
{
  return test_eval_t::captureValue(newPtypeO(WHITE, PAWN))/2;
}

int gpsshogi::
ProgressFeatureBase::eval(const NumEffectState& state) const
{
  test_eval_t eval(state);
  int progress = 0;
  for (size_t i=0; i<all.size(); ++i) {
    const int value = all[i].eval(state);
    progress += value;
  }
  int max = maxProgress();
  return eval.progressIndependentValue()*max
      + eval.openingValue()*(max - progress)
      + eval.endgameValue()*progress;    
}

bool gpsshogi::
ProgressFeatureBase::load(const char *filename)
{
  boost::scoped_array<double> values(new double[dimension()]);
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  setWeight(&values[0]);
  return is;
}

void gpsshogi::
ProgressFeatureBase::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<all.size(); ++i) {
    for (size_t j=0; j<all[i].dimension(); ++j)
      os << all[i].value(j) << std::endl;
  }
  os << max_progress << std::endl;

  std::string f = filename;
  std::cerr << f << " " << f.find(".txt") << " " << f.substr(0, f.find(".txt")) + "-info.txt" << std::endl;
  
  if (f.find(".txt") != f.npos) {
    f = f.substr(0, f.find(".txt")) + "-info.txt";
    std::ofstream os(f.c_str());

    const time_t now = time(0);
    char ctime_buf[64];
    os << "# generated " << ctime_r(&now, ctime_buf);
    os << "#* all" << std::endl;
    for (size_t i=0; i<all.size(); ++i) 
      os << all[i].name() << " " << all[i].dimension() << std::endl;
  }
}

void gpsshogi::
ProgressFeatureBase::setWeight(const double *w)
{
  double scale = 0.0;
  for (size_t i=0; i<dimension(); ++i)
    scale += std::abs(w[i]);
  scale = meanAbsProgress()/scale*dimension();
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    all[i].setWeightScale(&w[0]+dim, scale);
    dim += all[i].dimension();
  }
  max_progress = round(w[dimension()-1]*scale);
}

void gpsshogi::
ProgressFeatureBase::saveWeight(double *w) const
{
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    all[i].saveWeight(&w[0]+dim);
    dim += all[i].dimension();
  }
}

void gpsshogi::
ProgressFeatureBase::features(const NumEffectState& state, double& value,
			   vector<std::pair<int, double> >& out,
			   int offset) const
{
  test_eval_t eval(state);

  int dim = 0, progress = 0;
  for (size_t i=0; i<all.size(); ++i) {
    double his_value = 0.0;
    all[i].features(state, his_value, out, offset+dim);
    progress += his_value;
    dim += all[i].dimension();
  }
  double scale = eval.endgameValue() - eval.openingValue();
  for (size_t i = 0; i < out.size(); ++i) {
    out[i].second *= scale;
  }
  out.push_back(std::make_pair(dimension()-1, eval.openingValue()+eval.progressIndependentValue()));
  int max = maxProgress();
  value = eval.progressIndependentValue()*max
      + eval.openingValue()*(max - progress)
      + eval.endgameValue()*progress;
}

void gpsshogi::
ProgressFeatureBase::showSummary(std::ostream& os) const
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].showSummary(os);
  os << "max_progress " << max_progress << "\n";
}

void gpsshogi::
ProgressFeatureBase::showAll(std::ostream& os) const
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].showAll(os);
  os << "max_progress " << max_progress << "\n";
}

void gpsshogi::
ProgressFeatureBase::setRandom()
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].setRandom();
}

/* ------------------------------------------------------------------------- */

gpsshogi::NullProgressFeatureEval::NullProgressFeatureEval()
{
  addFinished();
}

gpsshogi::NullProgressFeatureEval::~NullProgressFeatureEval()
{
}

double gpsshogi::NullProgressFeatureEval::meanAbsProgress() const
{
  return 1.0;
}

/* ------------------------------------------------------------------------- */

struct gpsshogi::HandProgressFeatureEval::HandProgress : public EvalComponent
{
  HandProgress() : EvalComponent(16)
  {
    for (int i=0; i<16; ++i)
      values[i] = i; // 1;
  }
  int eval(const osl::state::NumEffectState& state) const
  {
    return values[progress::Effect5x3(state).progress16().value()];
  }
  void features(const osl::state::NumEffectState& state, double& value, osl::stl::vector<std::pair<int, double> >& out, int offset) const
  {
    const int progress = progress::Effect5x3(state).progress16().value();
    out.push_back(std::make_pair(progress+offset, 1.0));
    value = values[progress];
  }
  const std::string name() const
  {
    return "HandProgress";
  }
  void showSummary(std::ostream& os) const
  {
    os << name();
    for (int i=0; i<16; ++i)
      os << ' ' << values[i];
    os << "\n";
  }
};

gpsshogi::HandProgressFeatureEval::HandProgressFeatureEval()
{
  all.push_back(new HandProgress());
  addFinished();
}

gpsshogi::HandProgressFeatureEval::~HandProgressFeatureEval()
{
}

double gpsshogi::HandProgressFeatureEval::meanAbsProgress() const
{
  return 8.0;
}

/* ------------------------------------------------------------------------- */

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
