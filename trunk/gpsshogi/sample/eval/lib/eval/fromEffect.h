/* fromEffect.h
 */
#ifndef _FROMEFFECT_H
#define _FROMEFFECT_H

#include "eval/eval.h"
namespace gpsshogi
{
  using namespace osl;

  class FromEffect : public EvalComponent
  {
  public:
    static std::pair<int,int> count(Player me, const NumEffectState& state, Position position);
    enum { DIM = 9 };
    FromEffect();
    ~FromEffect();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    int pieceValue(const NumEffectState& state, Piece p) const;
    static int index(Piece p, const NumEffectState& state)
    {
      std::pair<int,int> ad = count(p.owner(), state, p.position());
      return ad.first*3+ad.second;
    }
    static double scale(PtypeO);
  };
}


#endif /* _FROMEFFECT_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


