/* kingEval.cc
 */
#include "eval/kingEval.h"
#include "eval/indexCache.h"
#include "osl/centering5x3.h"
#include "osl/misc/fixedCapacityVector.h"
#include <iostream>
#include <iomanip>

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
PtypePosition::PtypePosition()
{
}

gpsshogi::
PtypePosition::~PtypePosition()
{
}

void gpsshogi::
PtypePosition::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  CArray<int, DIM> indices = {{ 0 }};
  for (int i=0; i<40; ++i) {
    Piece p = state.getPieceOf(i);
    if (! p.isOnBoard())
      continue;
    const int index = this->index(p);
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
PtypePosition::showSummary(std::ostream& os) const
{
  os << "PtypePosition " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int y=1; y<=9; ++y) {
    for (int x=1; x<=9; ++x) {
      os << std::setw(5) << value(index(Position(x,y), GOLD));
    }
    os << "\n";
  }
}

void gpsshogi::
PtypePosition::showAll(std::ostream& os) const
{
  os << "PtypePosition " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int p=PTYPE_MIN; p<PTYPE_SIZE; ++p) {
    Ptype ptype = static_cast<Ptype>(p);
    if (! isPiece(ptype))
      continue;
    os << ptype << "\n";
    for (int y=1; y<=9; ++y) {
      for (int x=1; x<=9; ++x) {
	os << std::setw(5) << value(index(Position(x,y), ptype));
      }
      os << "\n";
    }
  }
}

size_t gpsshogi::
PtypePosition::maxActive() const
{
  return 40;
}

/* ------------------------------------------------------------------------- */

gpsshogi::
KingArea::KingArea()
{
}

gpsshogi::
KingArea::~KingArea()
{
}

void gpsshogi::
KingArea::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  IndexCache<40> indices;

  {
    const Position black = state.getKingPosition(BLACK);
    const Position bcenter = Centering5x3::adjustCenter(black);
    for (int ix=0; ix<5; ++ix) {
      const int x = (black.x() > 5) ? bcenter.x()-2+ix : bcenter.x()+2-ix;
      for (int iy=0; iy<4; ++iy) {
	const int y=bcenter.y()-2+iy;
	const Piece p = state.getPieceAt(Position(x,y));
	const int index = this->index(BLACK, ix, iy, black, p);
	indices.add(index, 1.0);
	value += values[index];
      }
    }
  }
  {
    const Position white = state.getKingPosition(WHITE);
    const Position wcenter = Centering5x3::adjustCenter(white);
    for (int ix=0; ix<5; ++ix) {
      const int x = (white.x() >= 5) ? wcenter.x()-2+ix : wcenter.x()+2-ix;
      for (int iy=0; iy<4; ++iy) {
	const int y=wcenter.y()+2-iy;
	const Piece p = state.getPieceAt(Position(x,y));
	const int index = this->index(WHITE, ix, iy, white, p);
	indices.add(index, -1.0);
	value -= values[index];
      }
    }
  }
  indices.uniqWrite(v, offset);
}

void gpsshogi::
KingArea::showSummary(std::ostream& os) const
{
  os << "KingArea " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  os << "  King 1,9 v.s. EMPTY\n";
  for (int iy=0; iy<4; ++iy) {
    for (int ix=0; ix<5; ++ix) {
      os << std::setw(5) << value(index(BLACK, ix, iy, Position(1,9), Piece::EMPTY()));
    }
    os << "\n";
  }
  const Position black(8,8);
  const Position bcenter = Centering5x3::adjustCenter(black);
#if 0
  os << "  King 8,8 v.s. my Gold\n";
  for (int y=6; y<=9; ++y) {
    for (int x=9; x>=5; --x) {
      const int area_id = KingAreaFeature::areaIdBlack(black, bcenter, Position(x,y));
      os << std::setw(5) << value(index(BLACK, area_id, black, true, GOLD));
    }
    os << "\n";
  }
#endif
  os << "  King 8,8 v.s. my Rook\n";
  for (int y=6; y<=9; ++y) {
    for (int x=9; x>=5; --x) {
      const int area_id = KingAreaFeature::areaIdBlack(black, bcenter, Position(x,y));
      os << std::setw(5) << value(index(BLACK, area_id, black, true, ROOK));
    }
    os << "\n";
  }
}

void gpsshogi::
KingArea::showAll(std::ostream& os) const
{
  showSummary(os);
}

size_t gpsshogi::
KingArea::maxActive() const
{
  return 40;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
