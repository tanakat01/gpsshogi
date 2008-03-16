/* neighbor.cc
 */
#include "eval/neighbor.h"
#include "osl/effect_util/effectUtil.h"
#include <iostream>
#include <iomanip>

gpsshogi::
Neighbor::Neighbor(Direction d1)
  : EvalComponent(DIM), dir1(d1), dir2(d1)
{
}
gpsshogi::
Neighbor::Neighbor(Direction d1, Direction d2)
  : EvalComponent(DIM), dir1(d1), dir2(d2)
{
}

gpsshogi::
Neighbor::~Neighbor()
{
}

int gpsshogi::
Neighbor::index(PtypeO me, PtypeO pair)
{
  const bool same = isPiece(pair) ? (getOwner(me) == getOwner(pair)) : true;
  const Ptype self = getPtype(me);
  const Ptype neighbor = getPtype(pair);
  return ((self - PTYPE_PIECE_MIN)*(PTYPE_MAX+1)+neighbor)*2+same;
}

int gpsshogi::
Neighbor::index(Piece p, Direction d, const NumEffectState& state)
{
  assert(p.isPiece());
  const Position pos = Board_Table.nextPosition(p.owner(), p.position(), d);
  const Piece p2 = state.getPieceAt(pos);
  return index(p.ptypeO(), p2.ptypeO());
}

int gpsshogi::
Neighbor::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    result += weight(p.owner(), index(p, dir1, state));
    if (dir1 != dir2) {
      result += weight(p.owner(), index(p, dir2, state));
    }
  }
  return result;
}
int gpsshogi::
Neighbor::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  const Position from = moved.from();
  const Position to = moved.to();
  const Player player = moved.player();

  int result = last_value;
  for (Direction d = dir1; true; d = dir2) {
    // [from-d, from, from+d]
    if (! from.isPieceStand()) {
      const Position from0 = Board_Table.nextPosition(alt(player), from, d);
      const Position from1 = Board_Table.nextPosition(player, from, d);
      if (from0 != to) {
	const Piece p0 = state.getPieceAt(from0);
	if (p0.isOnBoardByOwner(player)) {
	  result -= weight(player, index(p0.ptypeO(), moved.oldPtypeO()));
	  result += weight(player, index(p0.ptypeO(), PTYPEO_EMPTY));
	}
      }
      if (from1 != to) {
	const Piece p1 = state.getPieceAt(from1);
	result -= weight(player, index(moved.oldPtypeO(), p1.ptypeO()));
	if (p1.isOnBoardByOwner(alt(player))) {
	  result -= weight(alt(player), index(p1.ptypeO(), moved.oldPtypeO()));
	  result += weight(alt(player), index(p1.ptypeO(), PTYPEO_EMPTY));
	}
      }
    }
    // [to-d, to, to+d]
    const Position to0 = Board_Table.nextPosition(alt(player), to, d);
    const Position to1 = Board_Table.nextPosition(player, to, d);
    if (from.isPieceStand() || to0 != from) {
      const Piece p0 = state.getPieceAt(to0);
      if (p0.isOnBoardByOwner(player)) {
	result -= weight(player, index(p0.ptypeO(), moved.capturePtypeOSafe()));
	result += weight(player, index(p0.ptypeO(), moved.ptypeO()));
      }
      if (moved.capturePtype() != PTYPE_EMPTY)
	result -= weight(alt(player), index(moved.capturePtypeO(), p0.ptypeO()));
    } else {			// to0 == from
      result -= weight(player, index(moved.oldPtypeO(), moved.capturePtypeOSafe()));
      if (moved.capturePtype() != PTYPE_EMPTY)
	result -= weight(alt(player), index(moved.capturePtypeO(), moved.oldPtypeO()));
    }
    if (from.isPieceStand() || to1 != from) {
      const Piece p1 = state.getPieceAt(to1);
      result += weight(player, index(moved.ptypeO(), p1.ptypeO()));
      if (p1.isOnBoardByOwner(alt(player))) {
	result -= weight(alt(player), index(p1.ptypeO(), moved.capturePtypeOSafe()));
	result += weight(alt(player), index(p1.ptypeO(), moved.ptypeO()));
      }
    } else {			// to1 == from
      result += weight(player, index(moved.ptypeO(), PTYPEO_EMPTY));
    }
    if (d == dir2)
      break;
  }
  return result;
}

void gpsshogi::
Neighbor::features(const NumEffectState& state, double& value,
		   vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  CArray<int, DIM> indices = {{ 0 }};
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    int index = this->index(p, dir1, state);
    indices[index] += (p.owner() == BLACK) ? 1 : -1;
    if (dir1 != dir2) {
      int index2 = this->index(p, dir2, state);
      indices[index2] += (p.owner() == BLACK) ? 1 : -1;
    }
  }
  for (int i=0; i<DIM; ++i) {
    if (indices[i] == 0)
      continue;
    v.push_back(std::make_pair(i+offset, indices[i]));
    value += values[i]*indices[i];
  }
}

void gpsshogi::
Neighbor::showSummary(std::ostream& os) const
{
  os << "Neighbor " << dir1 << " " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
