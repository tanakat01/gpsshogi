/* neighbor.h
 */
#ifndef _NEIGHBOR_H
#define _NEIGHBOR_H

#include "eval/eval.h"
#include "osl/eval/experimental/neighbor.h"
namespace gpsshogi
{
  using namespace osl;

  // 方向をtemplate にすれば、constructor の引数がなくなり、 PieceFeatureIncremental を使える
  template <class PieceProperty>
  class Neighbor : public EvalComponent, private osl::eval::experimental::Neighbor<PieceProperty>
  {
  public:
    typedef osl::eval::experimental::Neighbor<PieceProperty> NeighborFeature;
    typedef typename NeighborFeature::index_t index_t;

    explicit Neighbor(Direction d1);
    Neighbor(Direction d1, Direction d2);
    ~Neighbor();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;
    
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    int pieceValue(const NumEffectState& state, Piece p) const;
  };

  typedef Neighbor<osl::eval::experimental::NeighborAll::property_t> NeighborAll;
}

#endif /* _NEIGHBOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
