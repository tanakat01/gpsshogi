/* attackEval.cc
 */
#include "eval/attackEval.h"
#include <iostream>
#include <iomanip>

gpsshogi::
AttackEval::AttackEval()
  : EvalComponent(DIM)
{
}

gpsshogi::
AttackEval::~AttackEval()
{
}

int gpsshogi::
AttackEval::index(Position king, Position a, Ptype ptype)
{
  int x = std::max((int)min_x, std::min((int)max_x, abs(king.x()-a.x()))) - min_x;
  int y = std::max((int)min_y, std::min((int)max_y, king.y() - a.y())) - min_y;
  return (x * range_y + y)*PTYPE_SIZE+ptype;
}

int gpsshogi::
AttackEval::index(Piece king, Position a, Ptype ptype)
{
  Position k = king.position();
  if (king.owner() == BLACK) {
    k = k.rotate180();
    a = a.rotate180();
  }
  if (Ptype_Table.getMoveMask(ptype) == Ptype_Table.getMoveMask(GOLD))
    ptype = GOLD;
  return index(k, a, ptype);
}

int gpsshogi::
AttackEval::index(Piece king, Piece attack)
{
  return index(king, attack.position(), attack.ptype());
}

int gpsshogi::
AttackEval::pieceValue(const NumEffectState& state, Piece p) const
{
  if (p.position().isPieceStand() || p.ptype() == KING)
    return 0;
  const int index = this->index(state.getKingPiece(alt(p.owner())), p);
  return weight(p.owner(), index);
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
    const int index = this->index(p.owner() == BLACK ? white : black, p);
    const int v = sum(index);
    if (p.owner() == BLACK) {
      result += v;
    } else {
      result -= v;
    }
  }
  return result;
}
int gpsshogi::
AttackEval::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  if (moved.ptype() == KING)
    return AttackEval::eval(state);
  const Piece op_king = state.getKingPiece(alt(moved.player()));
  int result = last_value;
  if (! moved.isDrop()) {
    const int w = weight(moved.player(), index(op_king, moved.from(), moved.oldPtype()));
    result -= w;
  }
  const int w = weight(moved.player(), index(op_king, state.getPieceOnBoard(moved.to())));
  result += w;
  if (moved.capturePtype() != PTYPE_EMPTY) {
    const Piece my_king = state.getKingPiece(moved.player());
    result -= weight(alt(moved.player()), index(my_king, moved.to(), moved.capturePtype()));
  }
  return result;
}

void gpsshogi::
AttackEval::features(const NumEffectState& state, double& value,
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
    const int index = (p.owner() == BLACK) ? this->index(white, p) : this->index(black, p);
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
AttackEval::showSummary(std::ostream& os) const
{
  os << "Attack " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int y=1; y<=9; ++y) {
    for (int x=1; x<=9; ++x) {
      os << std::setw(5) 
	 << ((x == 5 && y == 5) ? 0 : sum(index(Position(5,5), Position(x,y), GOLD)));
    }
    os << "\n";
  }
}

void gpsshogi::
AttackEval::showAll(std::ostream& os) const
{
  os << "Attack " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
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
AttackEval::maxActive() const
{
  return 40;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
