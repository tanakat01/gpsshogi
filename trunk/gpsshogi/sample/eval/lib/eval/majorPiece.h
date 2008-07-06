/* majorPiece.h
 */
#ifndef _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H
#define _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H

#include "eval/eval.h"

namespace gpsshogi
{
  class RookYBase : public EvalComponent
  {
  protected:
    virtual bool isTarget(Piece rook) const = 0;
  public:
    RookYBase() : EvalComponent(9) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    virtual const std::string name() const { return "RookYBase"; };
  };

  class RookY : public RookYBase
  {
  protected:
    bool isTarget(Piece rook) const { return !rook.isPromoted(); }
  public:
    virtual const std::string name() const { return "RookY"; };
  };

  class PRookY : public RookYBase
  {
  protected:
    bool isTarget(Piece rook) const { return rook.isPromoted(); }
  public:
    virtual const std::string name() const { return "PRookY"; };
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
