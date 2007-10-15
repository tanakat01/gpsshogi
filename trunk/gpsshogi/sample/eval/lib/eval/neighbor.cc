/* neighbor.cc
 */
#include "eval/neighbor.h"
#include "osl/effect_util/effectUtil.h"
#include <iostream>
#include <iomanip>

gpsshogi::
Neighbor::Neighbor(Direction d1)
  : HasWeights<EvalBase>(DIM), dir1(d1), dir2(d1)
{
}
gpsshogi::
Neighbor::Neighbor(Direction d1, Direction d2)
  : HasWeights<EvalBase>(DIM), dir1(d1), dir2(d2)
{
}

gpsshogi::
Neighbor::~Neighbor()
{
}

int gpsshogi::
Neighbor::index(Piece p, Direction d, const NumEffectState& state)
{
  assert(p.isPiece());
  Ptype self = p.ptype();
  Position pos = Board_Table.nextPosition(p.owner(), p.position(), d);
  Piece p2 = state.getPieceAt(pos);
  Ptype neighbor = p2.ptype();
  bool same = isPiece(neighbor) ? (p2.owner() == p.owner()) : true;
  return ((self - PTYPE_PIECE_MIN)*(PTYPE_MAX+1)+neighbor)*2+same;
}

int gpsshogi::
Neighbor::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    if (p.owner() == BLACK) {
      result += values[index(p, dir1, state)];
    } else {
      result -= values[index(p, dir1, state)];
    }
    if (dir1 != dir2) {
      if (p.owner() == BLACK) {
	result += values[index(p, dir2, state)];
      } else {
	result -= values[index(p, dir2, state)];
      }
    }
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
      int index2 = this->index(p, dir1, state);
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
