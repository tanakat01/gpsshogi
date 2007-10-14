/* fromEffect.h
 */
#ifndef _FROMEFFECT_H
#define _FROMEFFECT_H

#include "eval/eval.h"
namespace gpsshogi
{
  using namespace osl;

  /** 移動元へのきき。attack defense は言葉の意味と逆で自分がattack */
  class FromEffect : public HasWeights<EvalBase>
  {
  public:
    static std::pair<int,int> count(Player me, const NumEffectState& state, Position position);
    enum { DIM = 9 };
    FromEffect();
    ~FromEffect();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static int index(Piece p, const NumEffectState& state)
    {
      std::pair<int,int> ad = count(p.owner(), state, p.position());
      return ad.first*3+ad.second;
    }
  };
}


#endif /* _FROMEFFECT_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


