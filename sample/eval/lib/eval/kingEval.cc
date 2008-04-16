/* kingEval.cc
 */
#include "eval/kingEval.h"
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
  : EvalComponent(DIM)
{
}

gpsshogi::
PtypePosition::~PtypePosition()
{
}

int gpsshogi::
PtypePosition::index(Position p, Ptype ptype)
{
  int x = p.x();
  if (x > 5)
    x = 10-x;
  --x;				// 0-4
  int y = p.y() - 1;		// 0-8
  if (Ptype_Table.getMoveMask(ptype) == Ptype_Table.getMoveMask(GOLD)
      && y > 4)
    ptype = GOLD;
  return (y*5 + x)*PTYPE_SIZE+ptype;
}

int gpsshogi::
PtypePosition::index(Player player, Position position, Ptype ptype)
{
  if (player == WHITE) 
    position = position.rotate180();
  return index(position, ptype);
}

int gpsshogi::
PtypePosition::index(Piece p)
{
  return index(p.owner(), p.position(), p.ptype());
}

int gpsshogi::
PtypePosition::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=0; i<40; ++i) {
    Piece p = state.getPieceOf(i);
    if (! p.isOnBoard())
      continue;
    int value = static_cast<int>(sum(index(p)));
    result += (p.owner() == BLACK) ? value : -value;
  }
  return result;
}
int gpsshogi::
PtypePosition::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  const Player player = moved.player();
  int result = last_value;
  if (!moved.isDrop())
    result -= weight(player, index(player, moved.from(), moved.oldPtype()));
  result += weight(player, index(player, moved.to(), moved.ptype()));
  if (moved.capturePtype() != PTYPE_EMPTY)
    result -= weight(alt(player), index(alt(player), moved.to(), moved.capturePtype()));
  return result;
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
      os << std::setw(5) << sum(index(Position(x,y), GOLD));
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
	os << std::setw(5) << sum(index(Position(x,y), ptype));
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
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
