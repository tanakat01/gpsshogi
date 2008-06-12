/* minorPiece.h
 */
#ifndef _GPSSSHOGI_SAMPLE_EVAL_LIB_MINORPIECE_H
#define _GPSSSHOGI_SAMPLE_EVAL_LIB_MINORPIECE_H

#include "eval/eval.h"

namespace gpsshogi
{
  class SilverRetreat : public EvalComponent
  {
  private:
    bool canRetreat(const osl::state::NumEffectState &state,
		    const osl::Piece silver) const;
  public:
    SilverRetreat() : EvalComponent(1) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "SilverRetreat"; };
  };

  class GoldRetreat : public EvalComponent
  {
  private:
    bool canRetreat(const osl::state::NumEffectState &state,
		    const osl::Piece gold) const;
  public:
    GoldRetreat() : EvalComponent(1) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "GoldRetreat"; };
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_MINORPIECE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
