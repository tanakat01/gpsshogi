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

  class RookPawnYX : public EvalComponentBoth
  {
  public:
    // rook y, pawn y, abs_x_diff_with_king, promoted, self/opp
    RookPawnYX() : EvalComponentBoth(9 * 10 * 9 * 2 * 2) { };
    void featuresOneNonUniq(
      const NumEffectState &state,
      IndexCacheI<MaxActiveWithDuplication> &features) const;
    const std::string name() const { return "RookPawnYX"; }
  private:
    int index(const NumEffectState &state, const Piece rook,
	      bool attack) const;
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
    int index(Player p, Position pos, Position king, bool horizontal,
	      bool promoted) const;
    void featureOne(const NumEffectState &state,
		    const Position king,
		    const Piece rook,
		    const Offset dir,
		    CArray<int, 612>& feature) const;
    bool is_attack;
  public:
    RookEffect(bool attack=true)
      : EvalComponent(612), is_attack(attack) { } // 2 * 2 * 9 * 17
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const NumEffectState &state, Move,
		       int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const {
      return is_attack ? "RookEffect" : "RookEffectDefense"; };
  };

  class BishopEffect : public EvalComponent
  {
  private:
    int evalOne(const NumEffectState &state, const Position king,
		const Piece bishop, const Direction dir) const;
    int index(Player p, Position pos, Position king, bool ur,
	      bool promoted) const;
    void featureOne(const NumEffectState &state,
		    const Position king,
		    const Piece bishop,
		    const Direction dir,
		    CArray<int, 612>& feature) const;
    bool is_attack;
  public:
    BishopEffect(bool attack=true)
      : EvalComponent(612), is_attack(attack) { } // 2 * 2 * 9 * 17
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const NumEffectState &state, Move,
		       int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const {
      return is_attack ? "BishopEffect" : "BishopEffectDefense"; };
  };

  template <osl::Ptype MajorPiece>
  class MajorEffectPiece : public EvalComponentBoth
  {
  private:
    PtypeO getPtypeO(const NumEffectState &state,
		     const Position pos, const Player player,
		     const Direction dir) const;
    void addPtypeO(const Piece rook,
		   const PtypeO ptypeO,
		   IndexCacheI<MaxActiveWithDuplication> &features) const;
  public:
    MajorEffectPiece() : EvalComponentBoth(PTYPEO_SIZE) { } 
    void showSummary(std::ostream &os) const;
    const std::string name() const
    { return (MajorPiece == ROOK ? "RookEffectPiece" : "BishopEffectPiece"); }
    size_t maxActive() const { return 16; }
    CArray<int, 2> evalWithUpdateBoth(
      const NumEffectState& state,
      Move moved,
      const CArray<int, 2> &last_values) const;
  protected:
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
  };

  class RookEffectPiece : public MajorEffectPiece<ROOK>
  {
  };
  class BishopEffectPiece : public MajorEffectPiece<BISHOP>
  {
  };

  template <osl::Ptype MajorPiece>
  class MajorEffectPieceKingRelative : public EvalComponentBoth
  {
  private:
    int index(Player p, Position pos, Position king,
	      PtypeO ptypeO, bool attack,
	      bool horizontal, bool promoted) const;
    void addOne(const NumEffectState &state,
		const Position pos, const Player player,
		const Direction dir, const bool promoted,
		IndexCacheI<MaxActiveWithDuplication> &features) const;
  public:
    MajorEffectPieceKingRelative()
      // attack, vertical, promoted, x_diff, y_diff
      : EvalComponentBoth(PTYPEO_SIZE * 2 * 2 * 2 * 9 * 17) { } 
    const std::string name() const
    {
      return MajorPiece == ROOK ? "RookEffectPieceKingRelative" :
	"BishopEffectPieceKingRelative";
    }
    size_t maxActive() const { return 32; }
  protected:
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
  };

  class RookEffectPieceKingRelative
    : public MajorEffectPieceKingRelative<ROOK>
  {
  };
  class BishopEffectPieceKingRelative
    : public MajorEffectPieceKingRelative<BISHOP>
  {
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
