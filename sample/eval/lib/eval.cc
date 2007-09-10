 /* eval.cc
 */
#include "eval.h"
#include "osl/eval/pieceEval.h"
#include <fstream>
#include <iostream>
#include <iomanip>

gpsshogi::
EvalBase::~EvalBase()
{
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

template <class EvalOrEvalBase>
gpsshogi::
HasWeights<EvalOrEvalBase>::HasWeights(size_t idim)
  : values(idim), dim(idim)
{
}
    
template <class EvalOrEvalBase>
gpsshogi::
HasWeights<EvalOrEvalBase>::~HasWeights()
{
}

template <class EvalOrEvalBase>
void gpsshogi::HasWeights<EvalOrEvalBase>::
setWeightScale(const double *w, const double& scale) 
{
  for (size_t i=0; i<dim; ++i)
    values[i] = (int)(w[i]*scale);
}

/* ------------------------------------------------------------------------- */

gpsshogi::
PieceEval::PieceEval() : HasWeights<Eval>(PTYPE_SIZE)
{
  for (size_t i=0; i<dimension(); ++i)
    values[i] = eval::Ptype_Eval_Table.value(static_cast<Ptype>(i))*100/128;
#if 0
  for (size_t i=0; i<dimension(); ++i) {
    const Ptype ptype = static_cast<Ptype>(i);
    if (! isPiece(ptype)) {
      values[i] = 0;
      continue;
    }
    values[i] = isMajor(ptype)*600 + (ptype == GOLD || isPromoted(ptype))*200 + 400;
  }
  values[PAWN] = 100;
#endif
#if 0
  std::fill(&values[0], &values[0]+dim, 100);
  // std::fill(&values[0], &values[0]+dim, 400);
  // values[PAWN] = 100;
#endif
}

gpsshogi::
PieceEval::~PieceEval()
{
}

int gpsshogi::
PieceEval::eval(const NumEffectState& state) const
{
  int sum = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
    const int value = this->value(piece.ptype());
    sum += (piece.owner()==BLACK) ? value : -value;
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
    os << values[i] << std::endl;
}

void gpsshogi::
PieceEval::setWeight(const double* w)
{
  setWeightScale(w, 100.0/w[PAWN]);
}

void gpsshogi::
PieceEval::features(const NumEffectState& state, double& value,
		    vector<std::pair<int, double> >& diffs, int offset) const
{
  assert(diffs.size() == 0);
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
gpsshogi::
KingEval::KingEval()
  : HasWeights<EvalBase>(9*5)
{
}

gpsshogi::
KingEval::~KingEval()
{
}

int gpsshogi::
KingEval::index(Position p)
{
  int x = p.x();
  if (x > 5)
    x = 10-x;
  if (p.y() < 4)		// king only
    x = 1;
  return (p.y()-1)*5+x-1;
}

int gpsshogi::
KingEval::index(Piece p)
{
  Position pos = p.position();
  if (p.owner() == WHITE) 
    pos = pos.rotate180();
  return index(pos);
}

int gpsshogi::
KingEval::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=Ptype_Table.getIndexMin(KING); 
       i<Ptype_Table.getIndexLimit(KING);
       ++i) {
    Piece king = state.getPieceOf(i);
    int value = values[index(king)];
    result += (king.owner() == BLACK) ? value : -value;
  }
  return result;
}

void gpsshogi::
KingEval::setWeight(const double*w)
{
  setWeightScale(w, 1.0);
}


void gpsshogi::
KingEval::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  for (int i=Ptype_Table.getIndexMin(KING); 
       i<Ptype_Table.getIndexLimit(KING);
       ++i) {
    Piece p = state.getPieceOf(i);
    int index = this->index(p);
    v.push_back(std::make_pair(index+offset, (p.owner() == BLACK) ? 1.0 : -1.0));
    value += (p.owner() == BLACK) ? values[index] : -values[index];
  }
}

void gpsshogi::
KingEval::showSummary(std::ostream& os) const
{
  os << "King " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int y=1; y<=9; ++y) {
    for (int x=1; x<=9; ++x) {
      os << std::setw(5) << values[index(Position(x,y))];
    }
    os << "\n";
  }
}

/* ------------------------------------------------------------------------- */
gpsshogi::
AttackEval::AttackEval()
  : HasWeights<EvalBase>(DIM)
{
}

gpsshogi::
AttackEval::~AttackEval()
{
}

int gpsshogi::
AttackEval::index(Position king, Position a, Ptype ptype)
{
  int x = abs(king.x()-a.x());	// 0..8
  int y = king.y() - a.y() + 8;	// 0..16
  return (y*9+x)*PTYPE_SIZE+ptype;
}

int gpsshogi::
AttackEval::index(Piece king, Piece attack)
{
  Position k = king.position();
  Position a = attack.position();
  if (king.owner() == BLACK) {
    k = k.rotate180();
    a = a.rotate180();
  }
  Ptype ptype = attack.ptype();
  if (Ptype_Table.getMoveMask(ptype) == Ptype_Table.getMoveMask(GOLD))
    ptype = GOLD;
  return index(k, a, ptype);
}

int gpsshogi::
AttackEval::eval(const NumEffectState& state) const
{
  int result = 0;
  Piece black = state.getKingPiece(BLACK);
  Piece white = state.getKingPiece(WHITE);
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand() || p.ptype() == KING)
      continue;
    if (p.owner() == BLACK) {
      result += values[index(white, p)];
    } else {
      result -= values[index(black, p)];
    }
  }
  return result;
}

void gpsshogi::
AttackEval::setWeight(const double*w)
{
  setWeightScale(w, 1.0);
}

void gpsshogi::
AttackEval::features(const NumEffectState& state, double& value,
		     vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  Piece black = state.getKingPiece(BLACK);
  Piece white = state.getKingPiece(WHITE);
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand() || p.ptype() == KING)
      continue;
    int index = (p.owner() == BLACK) ? this->index(white, p) : this->index(black, p);
    v.push_back(std::make_pair(index+offset, (p.owner() == BLACK) ? 1.0 : -1.0));
    value += (p.owner() == BLACK) ? values[index] : -values[index];
  }
}

void gpsshogi::
AttackEval::showSummary(std::ostream& os) const
{
  os << "Attack " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int y=1; y<=9; ++y) {
    for (int x=1; x<=9; ++x) {
      os << std::setw(5) << values[index(Position(5,5), Position(x,y), GOLD)];
    }
    os << "\n";
  }
}

void gpsshogi::
AttackEval::showAll(std::ostream& os) const
{
  for (int p=PTYPE_MIN; p<PTYPE_SIZE; ++p) {
    Ptype ptype = static_cast<Ptype>(p);
    if (! isPiece(ptype))
      continue;
    os << ptype << "\n";
    for (int y=1; y<=9; ++y) {
      for (int x=1; x<=5; ++x) {
	os << std::setw(5) << values[index(Position(5,9), Position(x,y), ptype)];
      }
      os << "\n";
    }
    for (int y=2; y<=9; ++y) {
      for (int x=1; x<=5; ++x) {
	os << std::setw(5) << values[index(Position(5,1), Position(x,y), ptype)];
      }
      os << "\n";
    }
  }
}

/* ------------------------------------------------------------------------- */

gpsshogi::
RichEval::RichEval()
{
  // others.push_back(new KingEval);
  others.push_back(new AttackEval);
}

gpsshogi::
RichEval::~RichEval()
{
}

int gpsshogi::
RichEval::eval(const NumEffectState& state) const
{
  int sum = piece.eval(state);
  for (size_t i=0; i<others.size(); ++i)
    sum += others[i].eval(state);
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
  for (size_t i=0; i<piece.dimension(); ++i)
    os << piece.value(i) << std::endl;
  for (size_t i=0; i<others.size(); ++i) {
    for (size_t j=0; j<others[i].dimension(); ++j)
      os << others[i].value(j) << std::endl;
  }
}

void gpsshogi::
RichEval::setWeight(const double *w)
{
  double pawn = 100/w[PAWN];
  piece.setWeightScale(&w[0], pawn);
  int dim = piece.dimension();
  for (size_t i=0; i<others.size(); ++i) {
    others[i].setWeightScale(&w[0]+dim, pawn);
    dim += others[i].dimension();
  }
}

void gpsshogi::
RichEval::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& out, int offset) const
{
  piece.features(state, value, out, offset);
  int dim = piece.dimension();
  for (size_t i=0; i<others.size(); ++i) {
    others[i].features(state, value, out, offset+dim);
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
  piece.showAll(os);
  for (size_t i=0; i<others.size(); ++i)
    others[i].showAll(os);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
