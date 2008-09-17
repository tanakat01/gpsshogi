#ifndef GPSSHOGI_SAMPLE_EVAL_LIB_PIECESTAND_H
#define GPSSHOGI_SAMPLE_EVAL_LIB_PIECESTAND_H

#include "eval/pieceFeature.h"
#include "osl/pieceStand.h"

namespace gpsshogi
{
  class SimplePieceStand : public EvalComponent
  {
  public:
    SimplePieceStand() : EvalComponent(osl::PieceStand::order.size()) {
    }
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const osl::state::NumEffectState &state,
		       osl::Move moved, int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "SimplePieceStand"; };
  };

  class PieceStand : public EvalComponent
  {
  public:
    PieceStand() : EvalComponent(osl::Piece::SIZE) {
    }
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const osl::state::NumEffectState &state,
		       osl::Move moved, int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "PieceStand"; };
  };

  class NonPawnPieceStand : public EvalComponent
  {
  public:
    NonPawnPieceStand() : EvalComponent(21) { }  // 0 to 20 (40 - 18 - 2).
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "NonPawnPieceStand"; };
  };
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
#endif // GPSSHOGI_SAMPLE_EVAL_LIB_PIECESTAND_H
