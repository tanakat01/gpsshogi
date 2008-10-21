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

  class NonPawnPieceStandCombination : public EvalComponentBoth
  {
  public:
    // 3 * 3 * 5 * 5 * 5 * 5
    // rook bishop gold silver knight lance
    NonPawnPieceStandCombination() : EvalComponentBoth(5625) { }
    const std::string name() const { return "NownPawnPieceStandCombination"; }
    size_t maxActive() const { return 4; };
  protected:
    void featuresOne(const NumEffectState &,
		     vector<std::pair<int, int> >&) const;
  private:
    int index(int rook, int bishop, int gold, int silver,
	       int knight, int lance) const
    {
      return lance +
	5 * (knight + 5 * (silver + 5 * (gold + 5 * (3 * bishop + rook))));
    }
  };

  class NonPawnPieceStandTurn : public EvalComponentBoth
  {
  public:
    NonPawnPieceStandTurn() : EvalComponentBoth(44) { }
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "NownPawnPieceStandCombination"; }
  protected:
    void featuresOne(const NumEffectState &,
		     vector<std::pair<int, int> >&) const;
  private:
    int index(Player player, Player turn, Ptype ptype, int count) const
    {
      return Ptype_Table.getIndexMin(ptype) - 18 + count +
	(turn == player ? 22 : 0);
    }
  };

}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
#endif // GPSSHOGI_SAMPLE_EVAL_LIB_PIECESTAND_H
