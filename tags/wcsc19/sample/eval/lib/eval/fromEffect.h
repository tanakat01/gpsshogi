/* fromEffect.h
 */
#ifndef _FROMEFFECT_H
#define _FROMEFFECT_H

#include "eval/pieceFeature.h"
#include "osl/eval/experimental/fromEffect.h"

namespace gpsshogi
{
  using namespace osl;

  typedef osl::eval::experimental::FromEffect FromEffectFeature;

  class FromEffect : public PieceFeatureIncremental<FromEffectFeature>
  {
  public:
    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    const std::string name() const { return "FromEffect"; };
  };
}


#endif /* _FROMEFFECT_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
