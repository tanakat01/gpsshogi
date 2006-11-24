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

size_t gpsshogi::
PieceEval::dimension() const
{
  return values.size();
}

double gpsshogi::
PieceEval::differential(const NumEffectState& state, size_t index) const
{
  const Ptype ptype = static_cast<Ptype>(index);
  if (! isPiece(ptype) || ptype == PAWN)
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
    os << ptype << " " << values[i] << "  ";
    if (ptype == KING)
      os << std::endl;
  }
  os << std::endl;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
