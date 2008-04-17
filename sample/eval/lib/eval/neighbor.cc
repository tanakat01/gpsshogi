/* neighbor.cc
 */
#include "eval/neighbor.h"
#include "osl/effect_util/effectUtil.h"
#include <iostream>
#include <iomanip>

template <class PieceProperty>
gpsshogi::
Neighbor<PieceProperty>::Neighbor(Direction d1)
  : EvalComponent(NeighborFeature::DIM), 
    NeighborFeature(d1)
{
}
template <class PieceProperty>
gpsshogi::
Neighbor<PieceProperty>::Neighbor(Direction d1, Direction d2)
  : EvalComponent(NeighborFeature::DIM),
    NeighborFeature(d1, d2)
{
}

template <class PieceProperty>
gpsshogi::
Neighbor<PieceProperty>::~Neighbor()
{
}

template <class PieceProperty>
int gpsshogi::
Neighbor<PieceProperty>::pieceValue(const NumEffectState& state, Piece p) const
{
  return NeighborFeature::pieceValue(state, p, *this);
}

template <class PieceProperty>
int gpsshogi::
Neighbor<PieceProperty>::eval(const NumEffectState& state) const
{
  return NeighborFeature::eval(state, *this);
}


template <class PieceProperty>
int gpsshogi::
Neighbor<PieceProperty>::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  return NeighborFeature::evalWithUpdate(state, moved, last_value, *this);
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
    index_t index = this->index(p, this->dir1, state);
    for (size_t j=0; j<index.size(); ++j)
      indices.push_back(std::make_pair(index[j], (p.owner() == BLACK) ? 1.0 : -1.0));
    if (this->dir1 != this->dir2) {
      index_t index2 = this->index(p, this->dir2, state);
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
  os << "Neighbor " << this->dir1 << " " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
}

template <class PieceProperty>
void gpsshogi::
Neighbor<PieceProperty>::showAll(std::ostream& os) const
{
  const int min = values.min(), max = values.max();
  os << "Neighbor " << this->dir1 << " " << min << " " << values.sum()/(double)dimension() << " " << max << "\n";
}

template <class PieceProperty>
size_t gpsshogi::
Neighbor<PieceProperty>::maxActive() const
{
  int result = PieceProperty::size*40;
  if (this->dir1 != this->dir2)
    result *= 2;
  return result;
}

namespace gpsshogi
{
  template class Neighbor<osl::eval::experimental::NeighborAll::property_t>;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
