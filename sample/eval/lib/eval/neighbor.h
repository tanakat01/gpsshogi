/* neighbor.h
 */
#ifndef _NEIGHBOR_H
#define _NEIGHBOR_H

#include "eval/eval.h"
namespace gpsshogi
{
  using namespace osl;

  class Neighbor : public HasWeights<EvalBase>
  {
    Direction dir1, dir2;
  public:
    enum { DIM = (PTYPE_MAX+1-PTYPE_PIECE_MIN)*(PTYPE_MAX+1-PTYPE_MIN)*2 }; // self * all
    explicit Neighbor(Direction d1);
    Neighbor(Direction d1, Direction d2);
    ~Neighbor();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static int index(Piece, Direction, const NumEffectState& state);
  };
}

#endif /* _NEIGHBOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


