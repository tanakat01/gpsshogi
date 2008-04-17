/* defenseEval.h
 */
#ifndef _DEFENSEEVAL_H
#define _DEFENSEEVAL_H

#include "eval/eval.h"
#include "eval/pieceFeature.h"
#include "osl/eval/experimental/defenseKing.h"
namespace gpsshogi
{
  using namespace osl;

  class DefenseEval : public PieceFeatureIncremental<osl::eval::experimental::DefenseKing>
  {
  public:
    DefenseEval();
    ~DefenseEval();

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
  };

}
#endif /* _DEFENSEEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


