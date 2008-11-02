/* majorPiece.h
 */
#ifndef _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H
#define _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H

#include "eval/eval.h"
#include "eval/indexCache.h"

namespace gpsshogi
{
  using namespace osl;
  template <Ptype MajorPiece>
  class MajorPieceYBase : public EvalComponent
  {
  protected:
    virtual bool isTarget(Piece piece) const = 0;
  public:
    MajorPieceYBase() : EvalComponent(9) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    virtual const std::string name() const { return "MajorPieceYBase"; };
  };

  class RookY : public MajorPieceYBase<ROOK>
  {
  protected:
    bool isTarget(Piece rook) const { return !rook.isPromoted(); }
  public:
    virtual const std::string name() const { return "RookY"; };
  };

  class PRookY : public MajorPieceYBase<ROOK>
  {
  protected:
    bool isTarget(Piece rook) const { return rook.isPromoted(); }
  public:
    virtual const std::string name() const { return "PRookY"; };
  };

  class BishopY : public MajorPieceYBase<BISHOP>
  {
  protected:
    bool isTarget(Piece bishop) const { return !bishop.isPromoted(); }
  public:
    virtual const std::string name() const { return "BishopY"; };
  };

  class PBishopY : public MajorPieceYBase<BISHOP>
  {
  protected:
    bool isTarget(Piece bishop) const { return bishop.isPromoted(); }
  public:
    virtual const std::string name() const { return "PBishopY"; };
  };

  class RookPawn : public EvalComponent
  {
  public:
    // different value for rook and prook?
    // how about pawn under rook?
    RookPawn() : EvalComponent(1) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "RookPawn"; };
  };

  class RookPawnY : public EvalComponentBoth
  {
  public:
    // rook y, pawn y, promoted
    RookPawnY() : EvalComponentBoth(9 * 10 * 2) { };
    void featuresOneNonUniq(
      const NumEffectState &state,
      IndexCacheI<MaxActiveWithDuplication> &features) const;
    const std::string name() const { return "RookPawnY"; }
  private:
    int index(const NumEffectState &state, const Piece rook) const;
  };

  class AllMajor : public EvalComponent
  {
  public:
    AllMajor() : EvalComponent(1) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "AllMajor"; };
  };

  class RookEffect : public EvalComponent
  {
  private:
    int evalOne(const NumEffectState &state, const Position king,
		const Piece rook, const Offset dir) const;
    int index(Player p, Position pos, Position king, bool horizontal) const;
    void featureOne(const NumEffectState &state,
		    const Position king,
		    const Piece rook,
		    const Offset dir,
		    CArray<int, 306>& feature) const;
  public:
    RookEffect() : EvalComponent(306) { } // 2 * 9 * 17
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "RookEffect"; };
  };

  class BishopEffect : public EvalComponent
  {
  private:
    int evalOne(const NumEffectState &state, const Position king,
		const Piece bishop, const Direction dir) const;
    int index(Player p, Position pos, Position king, bool ur) const;
    void featureOne(const NumEffectState &state,
		    const Position king,
		    const Piece bishop,
		    const Direction dir,
		    CArray<int, 306>& feature) const;
  public:
    BishopEffect() : EvalComponent(306) { } // 2 * 9 * 17
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "BishopEffect"; };
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
