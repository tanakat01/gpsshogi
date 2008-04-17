/* attackEval.h
 */
#ifndef _ATTACKEVAL_H
#define _ATTACKEVAL_H

#include "eval/eval.h"
#include "eval/pieceFeature.h"
#include "osl/eval/experimental/attackKing.h"
namespace gpsshogi
{
  using namespace osl;

  class AttackEval : public PieceFeatureIncremental<osl::eval::experimental::AttackKing>
  {
  public:
    AttackEval();
    ~AttackEval();

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
  };

}
#endif /* _ATTACKEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
