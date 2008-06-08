/* pin.h
 */
#ifndef _GPSSSHOGI_SAMPLE_EVAL_LIB_PIN_H
#define _GPSSSHOGI_SAMPLE_EVAL_LIB_PIN_H

#include "eval/eval.h"
namespace gpsshogi
{
  class SimplePin : public EvalComponent
  {
  public:
    SimplePin();
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "SimplePin"; };
  };

  class Pin : public EvalComponent
  {
  private:
    int index(const Position king, const Piece piece) const;
  public:
    enum { DIM = (osl::PTYPE_MAX- osl::PTYPE_PIECE_MIN + 1) * 17 * 9};
    Pin() : EvalComponent(DIM) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    void showAll(std::ostream &os) const;
    size_t maxActive() const { return 16; }
    const std::string name() const { return "Pin"; };
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_PIN_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
