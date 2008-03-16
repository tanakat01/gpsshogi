/* neighbor.h
 */
#ifndef _NEIGHBOR_H
#define _NEIGHBOR_H

#include "eval/eval.h"
#include "osl/eval/evalTraits.h"
namespace gpsshogi
{
  using namespace osl;

  class Neighbor : public EvalComponent
  {
    Direction dir1, dir2;
  public:
    enum { DIM = (PTYPE_MAX+1-PTYPE_PIECE_MIN)*(PTYPE_MAX+1-PTYPE_MIN)*2 }; // self * all
    explicit Neighbor(Direction d1);
    Neighbor(Direction d1, Direction d2);
    ~Neighbor();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static int index(Piece, Direction, const NumEffectState& state);
    static int index(PtypeO me, PtypeO pair);

    int weight(Player owner, int index) const
    {
      return osl::eval::delta(owner) * values[index];
    }
  };
}

#endif /* _NEIGHBOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


