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
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
