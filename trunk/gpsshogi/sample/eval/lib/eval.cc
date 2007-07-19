 /* eval.cc
 */
#include "eval.h"
#include "osl/eval/pieceEval.h"
#include <fstream>
#include <iostream>

gpsshogi::
Eval::~Eval()
{
}    

void gpsshogi::
Eval::showSummary(std::ostream&) const
{
}

/* ------------------------------------------------------------------------- */

gpsshogi::
PieceEval::PieceEval()
{
  for (size_t i=0; i<values.size(); ++i)
    values[i] = eval::Ptype_Eval_Table.value(static_cast<Ptype>(i))*100/128;
#if 0
  for (size_t i=0; i<values.size(); ++i) {
    const Ptype ptype = static_cast<Ptype>(i);
    if (! isPiece(ptype)) {
      values[i] = 0;
      continue;
    }
    values[i] = isMajor(ptype)*600 + (ptype == GOLD || isPromoted(ptype))*200 + 400;
  }
  values[PAWN] = 100;
  // std::fill(values.begin(), values.end(), 100);
#endif
#if 0
  std::fill(values.begin(), values.end(), 400);
  values[PAWN] = 100;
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
  for (size_t i=0; i<values.size(); ++i)
    is >> values[i];
  return is;
}

void gpsshogi::
PieceEval::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<values.size(); ++i)
    os << values[i] << std::endl;
}

void gpsshogi::
PieceEval::setWeight(const double* w)
{
  for (size_t i=0; i<values.size(); ++i)
    values[i] = (int)(w[i]*100/w[PAWN]);
}

size_t gpsshogi::
PieceEval::dimension() const
{
  return values.size();
}

void gpsshogi::
PieceEval::features(const NumEffectState& state, double& value,
		    vector<std::pair<int, double> >& diffs) const
{
  assert(diffs.size() == 0);
  value = 0.0;
  for (size_t i=0; i<dimension(); ++i) {
    const double d = differential(state, i);
    if (d) {
      diffs.push_back(std::make_pair((int)i, d));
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
  for (size_t i=0; i<values.size(); ++i) {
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
#if 0
gpsshogi::
KingEval::KingEval()
{
  std::fill(values.begin(), values.end(), 0);
  for (int i=0; i<PTYPE_SIZE; ++i)
    values[i] = eval::Ptype_Eval_Table.value(static_cast<Ptype>(i))*100/128;
#if 0
  for (size_t i=0; i<values.size(); ++i) {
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
  std::fill(values.begin(), values.end(), 400);
  values[PAWN] = 100;
#endif
}

gpsshogi::
KingEval::~KingEval()
{
}

void gpsshogi::
KingEval::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& diffs) const
{
  assert(diffs.size() == 0);

  diffs.resize(PTYPE_SIZE);
  for (int i=0; i<PTYPE_SIZE; ++i)
    diffs[i] = std::make_pair(i,0.0);
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
#ifdef FIX_PAWN
    if (piece.ptype() == PAWN)
      continue;
#endif
    diffs[piece.ptype()].second += (piece.owner()==BLACK) ? 1 : -1;
  }
  const Position black_king = state.getKingPosition<BLACK>();
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
    if (! piece.isOnBoard())
      continue;
    const int index = this->index(BLACK, black_king, 
				  piece.position(), piece.ptypeO());
    diffs.push_back(std::make_pair(index, 1.0));
  }
  const Position white_king = state.getKingPosition<WHITE>();
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
    if (! piece.isOnBoard())
      continue;    
    const int index = this->index(WHITE, white_king, 
				  piece.position(), piece.ptypeO());
    diffs.push_back(std::make_pair(index, 1.0));
  }

  value = 0;
  for (size_t i=0; i<diffs.size(); ++i)
    value += this->value(diffs[i].first)*diffs[i].second;
}

int gpsshogi::
KingEval::eval(const NumEffectState& state) const
{
  int sum = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
    const int value = this->value(piece.ptype());
    sum += (piece.owner()==BLACK) ? value : -value;
  }
  const Position black_king = state.getKingPosition<BLACK>();
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
    if (! piece.isOnBoard())
      continue;    
    sum += 
      this->values[index(BLACK, black_king, piece.position(), piece.ptypeO())];
  }
  const Position white_king = state.getKingPosition<WHITE>();
  for (int i=0; i<Piece::SIZE; ++i) {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard())
      continue;    
    sum += 
      this->values[index(WHITE, white_king, piece.position(), piece.ptypeO())];
  }
  return sum;
}

bool gpsshogi::
KingEval::load(const char *filename)
{
  std::ifstream is(filename);
  for (size_t i=0; i<values.size(); ++i)
    is >> values[i];
  return is;
}

void gpsshogi::
KingEval::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<values.size(); ++i)
    os << values[i] << std::endl;
}

size_t gpsshogi::
KingEval::dimension() const
{
  return values.size();
}

void gpsshogi::
KingEval::showSummary(std::ostream& os) const
{
  for (int i=0; i<PTYPE_SIZE; ++i) {
    const Ptype ptype = static_cast<Ptype>(i);
    if (! isPiece(ptype))
      continue;
    os << ptype << " " << values[i] << "  ";
    if (ptype == KING)
      os << std::endl;
  }
  os << std::endl;
}
#endif
/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
