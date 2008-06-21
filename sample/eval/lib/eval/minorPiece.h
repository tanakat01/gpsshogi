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

  class PawnAdvance : public EvalComponent
  {
    bool cantAdvance(const NumEffectState &state, const Piece pawn) const
    {
      return cantAdvance(state, pawn.ptypeO(), pawn.position());
    }
    bool cantAdvance(const NumEffectState &state,
		     const PtypeO ptypeO, const Position position) const;
  public:
    PawnAdvance() : EvalComponent(1) { }
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const osl::state::NumEffectState &state,
		       osl::Move moved, int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "PawnAdvance"; };
  };

  class KnightAdvance : public EvalComponent
  {
    bool cantAdvance(const NumEffectState &state, const Piece pawn) const
    {
      return cantAdvance(state, pawn.ptypeO(), pawn.position());
    }
    bool cantAdvance(const NumEffectState &state,
		     const PtypeO ptypeO, const Position position) const;
  public:
    KnightAdvance() : EvalComponent(1) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "KnightAdvance"; };
  };

  class PawnDrop : public EvalComponent
  {
  private:
    bool is_attack;
  public:
    PawnDrop(bool attack=true) : EvalComponent(9), is_attack(attack) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const {
      return std::string("PawnDrop") + (is_attack ? "Attack" : "Defense"); };
  };

  class NoPawnOnStand :  public EvalComponent
  {
  private:
    enum State { OTHER = 0, BLACK = 1, WHITE = -1 };
    State getPawnState(const NumEffectState &state) const;
  public:
    NoPawnOnStand() : EvalComponent(1) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "NoPawnOnStand"; };
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_MINORPIECE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
