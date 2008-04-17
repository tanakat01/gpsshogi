/* defenseEval.cc
 */
#include "eval/defenseEval.h"
#include <iostream>
#include <iomanip>

gpsshogi::
DefenseEval::DefenseEval()
{
}

gpsshogi::
DefenseEval::~DefenseEval()
{
}

void gpsshogi::
DefenseEval::features(const NumEffectState& state, double& value,
		     vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  Piece black = state.getKingPiece(BLACK);
  Piece white = state.getKingPiece(WHITE);
  CArray<int, DIM> indices = {{ 0 }};
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand() || p.ptype() == KING)
      continue;
    const int index = (p.owner() == BLACK) ? this->index(black, p) : this->index(white, p);
    indices[index] += (p.owner() == BLACK) ? 1 : -1;
  }
  for (int i=0; i<DIM; ++i) {
    if (indices[i] == 0)
      continue;
    v.push_back(std::make_pair(i+offset, indices[i]));
    value += values[i]*indices[i];
  }
}

void gpsshogi::
DefenseEval::showSummary(std::ostream& os) const
{
  os << "Defense " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int y=1; y<=9; ++y) {
    for (int x=1; x<=9; ++x) {
      os << std::setw(5) 
	 << ((x == 5 && y == 5) ? 0 : value(index(Position(5,5), Position(x,y), GOLD)));
    }
    os << "\n";
  }
}

void gpsshogi::
DefenseEval::showAll(std::ostream& os) const
{
  os << "Defense " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int p=PTYPE_MIN; p<PTYPE_SIZE; ++p) {
    Ptype ptype = static_cast<Ptype>(p);
    if (! isPiece(ptype))
      continue;
    if ((Ptype_Table.getMoveMask(ptype) == Ptype_Table.getMoveMask(GOLD)
	&& ptype != GOLD)
	|| ptype == KING)
      continue;
    os << ptype << "\n";
    for (int y=1; y<=9; ++y) {
      for (int x=1; x<=9; ++x) {
	os << std::setw(5) 
	   << ((x == 9 && y == 9) ? 0 : value(index(Position(9,9), Position(x,y), ptype)));
      }
      os << "\n";
    }
    for (int y=2; y<=9; ++y) {
      for (int x=1; x<=9; ++x) {
	os << std::setw(5) << value(index(Position(9,1), Position(x,y), ptype));
      }
      os << "\n";
    }
  }
}

size_t gpsshogi::
DefenseEval::maxActive() const
{
  return 40;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
