/* eval.cc
 */
#include "eval/eval.h"
#include "eval/kingEval.h"
#include "eval/piecePair.h"
#include "eval/ptypeAttacked.h"
#include "eval/fromEffect.h"
#include "osl/eval/pieceEval.h"
#include "osl/eval/progressEval.h"
#include "osl/mobility/allMobility.h"
#include "osl/misc/fixedCapacityVector.h"
#include "osl/stl/stack.h"
#include <fstream>
#include <iostream>
#include <iomanip>

gpsshogi::
EvalValueStack::~EvalValueStack()
{
}    

gpsshogi::
EvalBase::~EvalBase()
{
}    

size_t gpsshogi::
EvalBase::maxActive() const
{
  return dimension();
}    

void gpsshogi::
EvalBase::showSummary(std::ostream&) const
{
}

void gpsshogi::
EvalBase::showAll(std::ostream& os) const
{
  showSummary(os);
}

int gpsshogi::
EvalBase::pieceValue(const NumEffectState&, Piece) const
{
  return 0;
}

bool gpsshogi::
EvalBase::hasPieceValue() const
{
  return false;
}

void gpsshogi::
EvalBase::showEvalSummary(const NumEffectState&) const
{
}

int gpsshogi::
EvalBase::pawnValue() const
{
  return 128;
}

/* ------------------------------------------------------------------------- */

gpsshogi::
PieceEval::PieceEval() : HasWeights<Eval>(PTYPE_SIZE)
{
  for (size_t i=0; i<dimension(); ++i)
    values[i] = eval::Ptype_Eval_Table.value(static_cast<Ptype>(i));
  values[KING] = 0;
}

gpsshogi::
PieceEval::~PieceEval()
{
}

struct IntValueStack : public gpsshogi::EvalValueStack
{
  osl::stack<int> values;
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top(); }
};

class gpsshogi::PieceEval::Stack : public IntValueStack
{
  const PieceEval *eval;
public:  
  Stack(PieceEval *e, const NumEffectState& state) : eval(e) { 
    values.push(eval->eval(state)); 
  }
  void push(const NumEffectState& /*new_state*/, Move moved)
  {
    values.push(values.top()+eval->diff(moved));
  }
};
gpsshogi::EvalValueStack *gpsshogi::
PieceEval::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}
int gpsshogi::
PieceEval::diff(Move moved) const
{
  int diff = value(moved.ptypeO()) - value(moved.oldPtypeO());
  if (moved.capturePtype() != PTYPE_EMPTY) {
    diff -= value(moved.capturePtypeO());
    diff += value(captured(moved.capturePtypeO()));
  }
  return diff;
}

int gpsshogi::
PieceEval::eval(const NumEffectState& state) const
{
  int sum = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
    sum += value(piece.ptypeO());
  }
  return sum;
}

bool gpsshogi::
PieceEval::load(const char *filename)
{
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  return is;
}

void gpsshogi::
PieceEval::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<dimension(); ++i)
  {
    if (static_cast<Ptype>(i) == KING)
      os << 12800 << std::endl;
    else
      os << values[i] << std::endl;
  }
}

void gpsshogi::
PieceEval::setWeight(const double* w)
{
  setWeightScale(w, 128.0/w[PAWN]);
}

void gpsshogi::
PieceEval::features(const NumEffectState& state, double& value,
		    vector<std::pair<int, double> >& diffs, int offset) const
{
  // assert(diffs.size() == 0); // XXX: fix PieceEvalComponent in progress.cc
  value = 0.0;
  for (size_t i=0; i<dimension(); ++i) {
    const double d = differential(state, i);
    if (d) {
      diffs.push_back(std::make_pair((int)i+offset, d));
      value += this->value(i)*d;
    }
  }
}

double gpsshogi::
PieceEval::differential(const NumEffectState& state, size_t index) const
{
  const Ptype ptype = static_cast<Ptype>(index);
  if (! isPiece(ptype)
#ifdef FIX_PAWN
      || ptype == PAWN
#endif
    )
    return 0.0;
  double result = 0.0;
  for (int i=Ptype_Table.getIndexMin(unpromote(ptype)); 
       i<Ptype_Table.getIndexLimit(unpromote(ptype)); ++i) {
    const Piece piece = state.getPieceOf(i);
    if (piece.ptype() != ptype) // promote
      continue;
	
    result += (piece.owner()==BLACK) ? 1.0 : -1.0;
  }
  return result;
}

void gpsshogi::
PieceEval::showSummary(std::ostream& os) const
{
  for (size_t i=0; i<dimension(); ++i) {
    const Ptype ptype = static_cast<Ptype>(i);
    if (! isPiece(ptype))
      continue;
    const char *name = Ptype_Table.getCsaName(ptype);
    os << name[0] << name[1] << " " << values[i] << "  ";
#if 0
    if (ptype == KING)
      os << std::endl;
#endif
  }
  os << std::endl;
}

/* ------------------------------------------------------------------------- */

int gpsshogi::
EvalComponent::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  return eval(state);
}

void gpsshogi::
EvalComponentBoth::featuresOne(const NumEffectState &state,
			       vector<std::pair<int, int> >&out) const
{
  IndexCacheI<MaxActiveWithDuplication> features;
  featuresOneNonUniq(state, features);
  features.uniqWrite(out, 0);
}
void gpsshogi::
EvalComponentBoth::featuresOneNonUniq(const NumEffectState &state,
				      IndexCacheI<MaxActiveWithDuplication>& out) const
{
  std::cerr << "FeaturesOneNonUniq not implemented" << std::endl;
}

/* ------------------------------------------------------------------------- */

gpsshogi::
RichEval::RichEval(int richness, bool fix)
  : fix_piece(fix)
{
  if (richness == 2) 
  {
    others.push_back(new PiecePair);
    others.push_back(new PtypePosition);
    others.push_back(new KingArea);
    others.push_back(new PtypeAttackedLong);
    others.push_back(new FromEffect);
  } 
  else
  {
    // tactical
    if (richness < 2)
      others.push_back(new PtypeAttacked);
    others.push_back(new FromEffect);
    if (richness) {
      // position
      others.push_back(new PtypePosition);
      others.push_back(new KingArea);
    }
  }

  // compute dimension
  {
    size_t sum = fix_piece ? (size_t)1 : piece.dimension();
    for (size_t i=0; i<others.size(); ++i)
      sum += others[i].dimension();
    dim = sum;
  }

  max_active = piece.maxActive();
  for (size_t i=0; i<others.size(); ++i)
    max_active += others[i].maxActive();
}

gpsshogi::
RichEval::~RichEval()
{
}

size_t gpsshogi::
RichEval::maxActive() const
{
  return max_active;
}

class gpsshogi::RichEval::Stack : public EvalValueStack
{
  const RichEval *eval;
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
  Stack(RichEval *ev, const NumEffectState& state) : eval(ev) { 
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
RichEval::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
RichEval::eval(const NumEffectState& state) const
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
RichEval::load(const char *filename)
{
  boost::scoped_array<double> values(new double[dimension()]);
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  setWeight(&values[0]);
  return is;
}

void gpsshogi::
RichEval::save(const char *filename) const
{
  std::ofstream os(filename);
  if (fix_piece) {
    os << 1 << std::endl;
  } else {
    for (size_t i=0; i<piece.dimension(); ++i)
      os << piece.value(i) << std::endl;
  }
  for (size_t i=0; i<others.size(); ++i) {
    for (size_t j=0; j<others[i].dimension(); ++j)
      os << others[i].value(j) << std::endl;
  }
}

void gpsshogi::
RichEval::setWeight(const double *w)
{
  double pawn = 1.0;
  if (fix_piece) {
    pawn = 1.0/w[0];
  } else {
    pawn = 128.0/w[PAWN];
    piece.setWeightScale(&w[0], pawn);
  }
  int dim = fix_piece ? 1 : piece.dimension();
  for (size_t i=0; i<others.size(); ++i) {
    others[i].setWeightScale(&w[0]+dim, pawn);
    dim += others[i].dimension();
  }
}

void gpsshogi::
RichEval::saveWeight(double *w) const
{
  if (fix_piece)
    w[0] = 0.0;
  else
    piece.saveWeight(&w[0]);
  int dim = fix_piece ? 1 : piece.dimension();
  for (size_t i=0; i<others.size(); ++i) {
    others[i].saveWeight(&w[0]+dim);
    dim += others[i].dimension();
  }
}

void gpsshogi::
RichEval::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& out, int offset) const
{
  if (fix_piece) {
    value = piece.eval(state);
    out.push_back(std::make_pair(0, value));
  } else {
    piece.features(state, value, out, offset);
  }
  int dim = fix_piece ? 1 : piece.dimension();
  for (size_t i=0; i<others.size(); ++i) {
    double his_value = 0.0;
    others[i].features(state, his_value, out, offset+dim);
    value += his_value;
    dim += others[i].dimension();
  }
}

void gpsshogi::
RichEval::showSummary(std::ostream& os) const
{
  piece.showSummary(os);
  for (size_t i=0; i<others.size(); ++i)
    others[i].showSummary(os);
}

void gpsshogi::
RichEval::showAll(std::ostream& os) const
{
  if (! fix_piece)
    piece.showAll(os);
  for (size_t i=0; i<others.size(); ++i)
    others[i].showAll(os);
}

void gpsshogi::
RichEval::setRandom()
{
  if (! fix_piece)
    piece.setRandom();
  for (size_t i=0; i<others.size(); ++i)
    others[i].setRandom();
}

int gpsshogi::
RichEval::pieceValue(const NumEffectState& state, Piece p) const
{
  int sum = 0;
  for (size_t i=0; i<others.size(); ++i)
    sum += others[i].pieceValue(state, p);
  return sum;
}

bool gpsshogi::
RichEval::hasPieceValue() const
{
  return true;
}

void gpsshogi::
RichEval::showEvalSummary(const NumEffectState& state) const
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

gpsshogi::
ProgressEval::ProgressEval() : HasWeights<Eval>(1+MobilityLimit*4)
{
  static bool initialized = false;
  if (! initialized) {
    initialized = true;
    osl::eval::ProgressEval::setUp();
  }
  std::fill(&values[0], &values[0]+dim, 1);
}

gpsshogi::
ProgressEval::~ProgressEval()
{
}

int gpsshogi::
ProgressEval::index(const NumEffectState& state, Piece p)
{
  assert(p.isOnBoard());
  assert(unpromote(p.ptype()) == BISHOP || unpromote(p.ptype()) == ROOK);
  int c = std::min(MobilityLimit-1, mobility::AllMobility::count(state,p));
  if (p.isPromoted())
    c += MobilityLimit;
  if (unpromote(p.ptype()) == ROOK)
    c += MobilityLimit*2;
  return 1 + c;			// 1 for osl::ProgressEval
}

class gpsshogi::ProgressEval::Stack : public EvalValueStack
{
  const ProgressEval *eval;
  struct Entry
  {
    int value;
    osl::eval::ProgressEval eval;
  };
  osl::stack<Entry> values;
public:  
  Stack(ProgressEval *ev, const NumEffectState& state) : eval(ev) { 
    Entry e = { eval->eval(state), osl::eval::ProgressEval(state) };
    values.push(e);
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.eval.update(new_state, moved);
    e.value = eval->evalOther(new_state) + e.eval.value()/16;
    values.push(e);
  }
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top().value; }
};
gpsshogi::EvalValueStack *gpsshogi::
ProgressEval::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
ProgressEval::eval(const NumEffectState& state) const
{
  return osl::eval::ProgressEval(state).value()/16
    + evalOther(state);
}

int gpsshogi::
ProgressEval::evalOther(const NumEffectState& state) const
{
  int sum = 0;
  osl::FixedCapacityVector<int,40> indices;
  for (int i=PtypeTraits<BISHOP>::indexMin;
       i<PtypeTraits<BISHOP>::indexLimit;++i)
    indices.push_back(i);
  for (int i=PtypeTraits<ROOK>::indexMin;
       i<PtypeTraits<ROOK>::indexLimit;++i)
    indices.push_back(i);
  
  // bishop, rook mobility
  for (size_t i=0; i<indices.size(); ++i) {
    const Piece p = state.getPieceOf(indices[i]);
    if (! p.isOnBoard())
      continue;
    const int index = this->index(state, p);
    const int value = this->value(index);
    sum += (p.owner()==BLACK) ? value : -value;  
  }
  return sum;
}

void gpsshogi::
ProgressEval::features(const NumEffectState& state, double& value,
		       vector<std::pair<int, double> >& diffs, int offset) const
{
  int pe = osl::eval::ProgressEval(state).value()/16;
  diffs.push_back(std::make_pair(0+offset, pe));
  value = pe*this->value(0);

  // bishop, rook mobility
  FixedCapacityVector<int,40> indices;
  for (int i=PtypeTraits<BISHOP>::indexMin;
       i<PtypeTraits<BISHOP>::indexLimit;++i)
    indices.push_back(i);
  for (int i=PtypeTraits<ROOK>::indexMin;
       i<PtypeTraits<ROOK>::indexLimit;++i)
    indices.push_back(i);
  for (size_t i=0; i<indices.size(); ++i) {
    const Piece p = state.getPieceOf(indices[i]);
    if (! p.isOnBoard())
      continue;
    const int index = this->index(state, p);
    const int v = this->value(index);
    diffs.push_back(std::make_pair(index+offset, (p.owner() == BLACK) ? 1.0 : -1.0));
    value += (p.owner()==BLACK) ? v : -v;
  }
}

bool gpsshogi::
ProgressEval::load(const char *filename)
{
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  return is;
}

void gpsshogi::
ProgressEval::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<dimension(); ++i)
    os << values[i] << std::endl;
}

void gpsshogi::
ProgressEval::setWeight(const double* w)
{
  setWeightScale(w, 1.0/w[0]);
}

void gpsshogi::
ProgressEval::showSummary(std::ostream& os) const
{
  for (size_t i=1; i<dimension(); ++i) {
    os << values[i] << "  ";
    if ((i % MobilityLimit) == 0)
      os << std::endl;
  }
  os << std::endl;
}

void gpsshogi::
ProgressEval::setRandom()
{
  HasWeights<Eval>::setRandom();
  values[0] = 1;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
