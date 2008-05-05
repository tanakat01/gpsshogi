/* progressRichEval.cc
 */
#include "eval/progressRichEval.h"
#include "osl/stl/stack.h"
#include <fstream>

#if 0
gpsshogi::
ProgressRichEval::ProgressRichEval()
{
  others.push_back(new PropertyEval);

  // compute dimension
  {
    size_t sum = 1;
    for (size_t i=0; i<others.size(); ++i)
      sum += others[i].dimension();
    dim = sum;
  }
}

gpsshogi::
ProgressRichEval::~ProgressRichEval()
{
}

class gpsshogi::ProgressRichEval::Stack : public EvalValueStack
{
  const ProgressRichEval *eval;
  enum { OthersLimit = 16 };
  struct Entry
  {
    int sum;
    int piece;
    CArray<int,OthersLimit> others;
    Entry() : sum(0) {}
  };
  osl::stack<Entry> values;
public:  
  Stack(ProgressRichEval *ev, const NumEffectState& state) : eval(ev) { 
    assert((int)eval->others.size() <= OthersLimit);
    Entry e;
    e.sum = e.piece = eval->piece.eval(state);
    for (size_t i=0; i<eval->others.size(); ++i) {
      e.others[i] = eval->others[i].eval(state);
      e.sum += e.others[i];
    }
    values.push(e);
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.piece += eval->piece.diff(moved);
    e.sum = e.piece;
    for (size_t i=0; i<eval->others.size(); ++i) {
      e.others[i] = eval->others[i].evalWithUpdate(new_state, moved, e.others[i]);
      // std::cerr << "push " << i << "  " << e.others[i] << "\n";
      e.sum += e.others[i];
    }
    values.push(e);
  }
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top().sum; }
};
gpsshogi::EvalValueStack * gpsshogi::
ProgressRichEval::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
ProgressRichEval::eval(const NumEffectState& state) const
{
  int sum = piece.eval(state);
  for (size_t i=0; i<others.size(); ++i) {
    const int value = others[i].eval(state);
    // std::cerr << "eval " << i << "  " << value << "\n";
    sum += value;
  }
  return sum;
}

bool gpsshogi::
ProgressRichEval::load(const char *filename)
{
  boost::scoped_array<double> values(new double[dimension()]);
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  setWeight(&values[0]);
  return is;
}

void gpsshogi::
ProgressRichEval::save(const char *filename) const
{
  std::ofstream os(filename);
  os << 1 << std::endl;
  for (size_t i=0; i<others.size(); ++i) {
    for (size_t j=0; j<others[i].dimension(); ++j)
      os << others[i].value(j) << std::endl;
  }
}

void gpsshogi::
ProgressRichEval::setWeight(const double *w)
{
  double pawn = 1.0;
  pawn = 1.0/w[0];
  int dim = 1;
  for (size_t i=0; i<others.size(); ++i) {
    others[i].setWeightScale(&w[0]+dim, pawn);
    dim += others[i].dimension();
  }
}

void gpsshogi::
ProgressRichEval::saveWeight(double *w) const
{
  w[0] = 1.0;
  int dim = 1;
  for (size_t i=0; i<others.size(); ++i) {
    others[i].saveWeight(&w[0]+dim);
    dim += others[i].dimension();
  }
}

void gpsshogi::
ProgressRichEval::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& out, int offset) const
{
  value = piece.eval(state);
  out.push_back(std::make_pair(0, value));
  int dim = 1;
  for (size_t i=0; i<others.size(); ++i) {
    double his_value = 0.0;
    others[i].features(state, his_value, out, offset+dim);
    value += his_value;
    dim += others[i].dimension();
  }
}

void gpsshogi::
ProgressRichEval::showSummary(std::ostream& os) const
{
  piece.showSummary(os);
  for (size_t i=0; i<others.size(); ++i)
    others[i].showSummary(os);
}

void gpsshogi::
ProgressRichEval::showAll(std::ostream& os) const
{
  for (size_t i=0; i<others.size(); ++i)
    others[i].showAll(os);
}

void gpsshogi::
ProgressRichEval::setRandom()
{
  for (size_t i=0; i<others.size(); ++i)
    others[i].setRandom();
}
#endif

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
