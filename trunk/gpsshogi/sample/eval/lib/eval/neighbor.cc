/* neighbor.cc
 */
#include "eval/neighbor.h"
#include "osl/effect_util/effectUtil.h"
#include <iostream>
#include <iomanip>

template <class PieceProperty>
gpsshogi::
Neighbor<PieceProperty>::Neighbor(Direction d1)
  : EvalComponent(DIM), dir1(d1), dir2(d1)
{
}
template <class PieceProperty>
gpsshogi::
Neighbor<PieceProperty>::Neighbor(Direction d1, Direction d2)
  : EvalComponent(DIM), dir1(d1), dir2(d2)
{
}

template <class PieceProperty>
gpsshogi::
Neighbor<PieceProperty>::~Neighbor()
{
}

template <class PieceProperty>
osl::CArray<int,PieceProperty::size> gpsshogi::
Neighbor<PieceProperty>::index(const NumEffectState& state, PtypeO me, Position me_pos, PtypeO pair)
{
  const bool same = isPiece(pair) ? (getOwner(me) == getOwner(pair)) : true;
  const Ptype self = getPtype(me);
  const Ptype neighbor = getPtype(pair);
  const int pair_index = ((self - PTYPE_PIECE_MIN)*(PTYPE_MAX+1)+neighbor)*2+same;
  index_t ret = PieceProperty::index(state, me, me_pos);
  for (size_t i=0; i<ret.size(); ++i)
    ret[i] += pair_index * PieceProperty::dim;
  return ret;
}

template <class PieceProperty>
osl::CArray<int,PieceProperty::size> gpsshogi::
Neighbor<PieceProperty>::index(Piece p, Direction d, const NumEffectState& state)
{
  assert(p.isPiece());
  const Position pos = Board_Table.nextPosition(p.owner(), p.position(), d);
  const Piece p2 = state.getPieceAt(pos);
  return index(state, p.ptypeO(), p.position(), p2.ptypeO());
}

template <class PieceProperty>
int gpsshogi::
Neighbor<PieceProperty>::pieceValue(const NumEffectState& state, Piece p) const
{
  if (p.position().isPieceStand())
    return 0;
  int result = 0;
  result += weight(p.owner(), index(p, dir1, state));
  if (dir1 != dir2) {
    result += weight(p.owner(), index(p, dir2, state));
  }
  return result;
}

template <class PieceProperty>
int gpsshogi::
Neighbor<PieceProperty>::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    result += pieceValue(state, p);
  }
  return result;
}

template <class PieceProperty>
int gpsshogi::
Neighbor<PieceProperty>::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  if (moved.ptype() == KING)
    return eval(state);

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
	  result -= weight(player, index(state, p0.ptypeO(), p0.position(), moved.oldPtypeO()));
	  result += weight(player, index(state, p0.ptypeO(), p0.position(), PTYPEO_EMPTY));
	}
      }
      if (from1 != to) {
	const Piece p1 = state.getPieceAt(from1);
	result -= weight(player, index(state, moved.oldPtypeO(), moved.from(), p1.ptypeO()));
	if (p1.isOnBoardByOwner(alt(player))) {
	  result -= weight(alt(player), index(state, p1.ptypeO(), p1.position(), moved.oldPtypeO()));
	  result += weight(alt(player), index(state, p1.ptypeO(), p1.position(), PTYPEO_EMPTY));
	}
      }
    }
    // [to-d, to, to+d]
    const Position to0 = Board_Table.nextPosition(alt(player), to, d);
    const Position to1 = Board_Table.nextPosition(player, to, d);
    if (from.isPieceStand() || to0 != from) {
      const Piece p0 = state.getPieceAt(to0);
      if (p0.isOnBoardByOwner(player)) {
	result -= weight(player, index(state, p0.ptypeO(), p0.position(), moved.capturePtypeOSafe()));
	result += weight(player, index(state, p0.ptypeO(), p0.position(), moved.ptypeO()));
      }
      if (moved.capturePtype() != PTYPE_EMPTY)
	result -= weight(alt(player), index(state, moved.capturePtypeO(), moved.to(), p0.ptypeO()));
    } else {			// to0 == from
      result -= weight(player, index(state, moved.oldPtypeO(), moved.from(), moved.capturePtypeOSafe()));
      if (moved.capturePtype() != PTYPE_EMPTY)
	result -= weight(alt(player), index(state, moved.capturePtypeO(), moved.to(), moved.oldPtypeO()));
    }
    if (from.isPieceStand() || to1 != from) {
      const Piece p1 = state.getPieceAt(to1);
      result += weight(player, index(state, moved.ptypeO(), moved.to(), p1.ptypeO()));
      if (p1.isOnBoardByOwner(alt(player))) {
	result -= weight(alt(player), index(state, p1.ptypeO(), p1.position(), moved.capturePtypeOSafe()));
	result += weight(alt(player), index(state, p1.ptypeO(), p1.position(), moved.ptypeO()));
      }
    } else {			// to1 == from
      result += weight(player, index(state, moved.ptypeO(), moved.to(), PTYPEO_EMPTY));
    }
    if (d == dir2)
      break;
  }
  return result;
}

template <class PieceProperty>
void gpsshogi::
Neighbor<PieceProperty>::features(const NumEffectState& state, double& value,
				  vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  // CArray<int, DIM> indices = {{ 0 }};

  FixedCapacityVector<std::pair<int,double>,PieceProperty::size*80> indices;

  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    index_t index = this->index(p, dir1, state);
    for (size_t j=0; j<index.size(); ++j)
      indices.push_back(std::make_pair(index[j], (p.owner() == BLACK) ? 1.0 : -1.0));
    if (dir1 != dir2) {
      index_t index2 = this->index(p, dir2, state);
      for (size_t j=0; j<index2.size(); ++j)
	indices.push_back(std::make_pair(index2[j], (p.owner() == BLACK) ? 1.0 : -1.0));
    }
  }
  std::sort(indices.begin(), indices.end());
  // uniq
  int cur = -1;
  double cur_weight = 0.0;
  
  for (size_t i=0; i < indices.size(); ++i) {
    if (indices[i].first != cur) {
      if (cur >= 0 && cur_weight != 0.0) {
	v.push_back(std::make_pair(cur+offset, cur_weight));
      }
      cur = indices[i].first;
      cur_weight = 0.0;
    }
    cur_weight += indices[i].second;
  }
  if (cur >= 0 && cur_weight != 0.0)
    v.push_back(std::make_pair(cur+offset, cur_weight));
#if 0
  for (int i=0; i<DIM; ++i) {
    if (indices[i] == 0)
      continue;
    v.push_back(std::make_pair(i+offset, indices[i]));
    value += values[i]*indices[i];
  }
#endif
}

template <class PieceProperty>
void gpsshogi::
Neighbor<PieceProperty>::showSummary(std::ostream& os) const
{
  os << "Neighbor " << dir1 << " " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
}

template <class PieceProperty>
void gpsshogi::
Neighbor<PieceProperty>::showAll(std::ostream& os) const
{
  const int min = values.min(), max = values.max();
  os << "Neighbor " << dir1 << " " << min << " " << values.sum()/(double)dimension() << " " << max << "\n";
}

template <class PieceProperty>
size_t gpsshogi::
Neighbor<PieceProperty>::maxActive() const
{
  int result = PieceProperty::size*40;
  if (dir1 != dir2)
    result *= 2;
  return result;
}

namespace gpsshogi
{
  template class Neighbor<U5<Identity,PositionX,PositionY,DefenseX,DefenseY> >;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
