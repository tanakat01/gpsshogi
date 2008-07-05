/* majorPiece.h
 */
#ifndef _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H
#define _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H

#include "eval/eval.h"

namespace gpsshogi
{
  class RookY : public EvalComponent
  {
  public:
    RookY() : EvalComponent(9) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "RookY"; };
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
