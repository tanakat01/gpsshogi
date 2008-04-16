/* defenseEval.cc
 */
#include "eval/defenseEval.h"
#include <iostream>
#include <iomanip>

gpsshogi::
DefenseEval::DefenseEval()
  : EvalComponent(DIM)
{
}

gpsshogi::
DefenseEval::~DefenseEval()
{
}

int gpsshogi::
DefenseEval::index(Position king, Position a, Ptype ptype)
{
  int x = std::max((int)min_x, std::min((int)max_x, abs(king.x()-a.x()))) - min_x;
  int y = std::max((int)min_y, std::min((int)max_y, king.y() - a.y())) - min_y;
  return (x * range_y + y)*PTYPE_SIZE+ptype;
}

int gpsshogi::
DefenseEval::index(Piece king, Position a, Ptype ptype)
{
  Position k = king.position();
  if (king.owner() == WHITE) {
    k = k.rotate180();
    a = a.rotate180();
  }
  if (Ptype_Table.getMoveMask(ptype) == Ptype_Table.getMoveMask(GOLD))
    ptype = GOLD;
  return index(k, a, ptype);
}
int gpsshogi::
DefenseEval::index(Piece king, Piece attack)
{
  return index(king, attack.position(), attack.ptype());
}

int gpsshogi::
DefenseEval::pieceValue(const NumEffectState& state, Piece p) const
{
  if (p.position().isPieceStand() || p.ptype() == KING)
    return 0;
  return weight(p.owner(), index(state.getKingPiece(p.owner()), p));
}

int gpsshogi::
DefenseEval::eval(const NumEffectState& state) const
{
  int result = 0;
  Piece black = state.getKingPiece(BLACK);
  Piece white = state.getKingPiece(WHITE);
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand() || p.ptype() == KING)
      continue;
    if (p.owner() == BLACK) {
      result += sum(index(black, p));
    } else {
      result -= sum(index(white, p));
    }
  }
  return result;
}
int gpsshogi::
DefenseEval::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  if (moved.ptype() == KING)
    return DefenseEval::eval(state);
  const Piece my_king = state.getKingPiece(moved.player());
  int result = last_value;
  if (! moved.isDrop()) {
    const int w = weight(moved.player(), index(my_king, moved.from(), moved.oldPtype()));
    result -= w;
  }
  const int w = weight(moved.player(), index(my_king, state.getPieceOnBoard(moved.to())));
  result += w;
  if (moved.capturePtype() != PTYPE_EMPTY) {
    const Piece op_king = state.getKingPiece(alt(moved.player()));
    result -= weight(alt(moved.player()), index(op_king, moved.to(), moved.capturePtype()));
  }
  return result;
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
	 << ((x == 5 && y == 5) ? 0 : sum(index(Position(5,5), Position(x,y), GOLD)));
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
	   << ((x == 9 && y == 9) ? 0 : sum(index(Position(9,9), Position(x,y), ptype)));
      }
      os << "\n";
    }
    for (int y=2; y<=9; ++y) {
      for (int x=1; x<=9; ++x) {
	os << std::setw(5) << sum(index(Position(9,1), Position(x,y), ptype));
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
