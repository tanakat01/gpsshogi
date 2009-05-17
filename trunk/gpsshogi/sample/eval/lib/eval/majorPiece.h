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

  class RookPawnY : public FeaturesOneNonUniq
  {
  public:
    // rook y, pawn y, promoted
    RookPawnY() : FeaturesOneNonUniq(9 * 10 * 2) { };
    void featuresOneNonUniq(
      const NumEffectState &state,
      IndexCacheI<MaxActiveWithDuplication> &features) const;
    const std::string name() const { return "RookPawnY"; }
    size_t maxActive() const { return 2; };
  private:
    int index(const NumEffectState &state, const Piece rook) const;
  };

  class RookPawnYX : public FeaturesOneNonUniq
  {
  public:
    // rook y, pawn y, abs_x_diff_with_king, promoted, self/opp
    RookPawnYX() : FeaturesOneNonUniq(9 * 10 * 9 * 2 * 2) { };
    void featuresOneNonUniq(
      const NumEffectState &state,
      IndexCacheI<MaxActiveWithDuplication> &features) const;
    const std::string name() const { return "RookPawnYX"; }
    size_t maxActive() const { return 2*2; };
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
  class MajorEffectPieceFeatures : public FeaturesOneNonUniq
  {
  public:
    PtypeO getPtypeO(const NumEffectState &state,
		     const Position pos, const Player player,
		     const Direction dir) const;
    void addPtypeO(const Piece rook,
		   const PtypeO ptypeO,
		   IndexCacheI<MaxActiveWithDuplication> &features) const;
  public:
    MajorEffectPieceFeatures() : FeaturesOneNonUniq(PTYPEO_SIZE) { } 
    void showSummary(const Weights&, std::ostream &os) const;
    const std::string name() const
    { return (MajorPiece == ROOK ? "RookEffectPiece" : "BishopEffectPiece"); }
    size_t maxActive() const { return 16; }
  protected:
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
  };
  template <osl::Ptype MajorPiece>
  class MajorEffectPiece : public EvalComponentBoth
  {
  public:
    MajorEffectPiece() : EvalComponentBoth(new MajorEffectPieceFeatures<MajorPiece>()) { } 
    CArray<int, 2> evalWithUpdateBoth(
      const NumEffectState& state,
      Move moved,
      const CArray<int, 2> &last_values) const;
  };

  class RookEffectPiece : public MajorEffectPiece<ROOK>
  {
  };
  class BishopEffectPiece : public MajorEffectPiece<BISHOP>
  {
  };

  template <osl::Ptype MajorPiece>
  class MajorEffectPieceStages : public EvalComponentStages
  {
  public:
    MajorEffectPieceStages() : EvalComponentStages(new MajorEffectPieceFeatures<MajorPiece>()) { } 
    MultiInt evalWithUpdateMulti(
      const NumEffectState& state,
      Move moved,
      const MultiInt &last_values) const;
  };
  class RookEffectPieceStages : public MajorEffectPieceStages<ROOK>
  {
  };
  class BishopEffectPieceStages : public MajorEffectPieceStages<BISHOP>
  {
  };

  template <osl::Ptype MajorPiece>
  class MajorEffectPieceQuad : public EvalComponentQuad
  {
  public:
    MajorEffectPieceQuad() : EvalComponentQuad(new MajorEffectPieceFeatures<MajorPiece>()) { } 
    CArray<int, 4> evalWithUpdateQuad(
      const NumEffectState& state,
      Move moved,
      const CArray<int, 4> &last_values) const;
  };

  class RookEffectPieceQuad : public MajorEffectPieceQuad<ROOK>
  {
  };
  class BishopEffectPieceQuad : public MajorEffectPieceQuad<BISHOP>
  {
  };

  template <osl::Ptype MajorPiece>
  class MajorEffectPieceKingRelative : public FeaturesOneNonUniq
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
      : FeaturesOneNonUniq(PTYPEO_SIZE * 2 * 2 * 2 * 9 * 17) { } 
    const std::string name() const
    {
      return MajorPiece == ROOK ? "RookEffectPieceKingRelative" :
	"BishopEffectPieceKingRelative";
    }
    size_t maxActive() const { return 32; }
    void showAllOne(const Weights&,
		    int n,
		    std::ostream &os) const;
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

  class BishopHead : public FeaturesOneNonUniq
  {
  public:
    // ptypeo.  Only when there's no support
    BishopHead() : FeaturesOneNonUniq(32) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "BishopHead"; }
  private:
    int index(Player player, PtypeO ptypeO) const
    {
      if (player == WHITE && isPiece(ptypeO))
      {
	ptypeO = newPtypeO(alt(getOwner(ptypeO)), getPtype(ptypeO));
      }
      return ptypeOIndex(ptypeO);
    }
  };

  class BishopHeadKingRelative : public FeaturesOneNonUniq
  {
  public:
    // ptypeo * 9 * 17. only self king
    BishopHeadKingRelative() : FeaturesOneNonUniq(32 * 9 * 17) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "BishopHeadKingRelative"; }
  private:
    int index(Player player, PtypeO ptypeO, int x_diff, int y_diff) const
    {
      if (player == WHITE && isPiece(ptypeO))
      {
	ptypeO = newPtypeO(alt(getOwner(ptypeO)), getPtype(ptypeO));
      }
      if (player == WHITE)
      {
	y_diff = -y_diff;
      }
      return (ptypeOIndex(ptypeO) * 9 + x_diff) * 17 + y_diff + 8;
    }
  };


  class RookPromoteDefense : public FeaturesOneNonUniq
  {
  public:
    // Attacked Ptype, Effect Ptype
    RookPromoteDefense() : FeaturesOneNonUniq(PTYPE_SIZE * PTYPE_SIZE) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "RookPromoteDefense"; }
  };

  class KingRookBishop : public FeaturesOneNonUniq
  {
  public:
    // rook rel x, y, bishop rel x, y, rook same player, bishop same player
    // rook promoted, bishop promoted (374544)
    KingRookBishop() : FeaturesOneNonUniq(9 * 17 * 9 * 17 * 2 * 2 * 2 * 2) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "KingRookBishop"; }
    size_t maxActive() const { return 24; }
  private:
    template <Player King>
    int index(const Position king, const Piece rook, const Piece bishop) const
    {
      const int rook_x = std::abs(king.x() - rook.position().x());
      const int bishop_x = std::abs(king.x() - bishop.position().x());
      const int rook_y = (King == BLACK ? rook.position().y() - king.y() : king.y() - rook.position().y());
      const int bishop_y = (King == BLACK ? bishop.position().y() - king.y() : king.y() - bishop.position().y());
      return bishop_y + 8 + 17 * (bishop_x + 9 * (rook_y + 8 + 17 * (rook_x + 9 * ((bishop.owner() == King ? 1 : 0) + 2 * ((rook.owner() == King ? 1 : 0) + 2 * (2 * (bishop.isPromoted() ? 1 : 0) + (rook.isPromoted() ? 1 : 0)))))));
    }
  };

  // N: 0 =>self
  //    1 =>opponent
  //    2 =>all
  template <int N>
  class NumPiecesBetweenBishopAndKing : public FeaturesOneNonUniq
  {
  public:
    NumPiecesBetweenBishopAndKing() : FeaturesOneNonUniq(9) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "NumPiecesBetweenBishopAndKing"; }
    size_t maxActive() const { return 2; }
    static int countBetween(const NumEffectState &state,
			    Position king, Piece bishop);
    void showAllOne(const Weights&,
		    int n,
		    std::ostream &os) const;
  };
  class NumPiecesBetweenBishopAndKingSelf
    : public NumPiecesBetweenBishopAndKing<0>
  {
  public:
    const std::string name() const
    {
      return "NumPiecesBetweenBishopAndKingSelf";
    }
  };
  class NumPiecesBetweenBishopAndKingOpp
    : public NumPiecesBetweenBishopAndKing<1>
  {
  public:
    const std::string name() const
    {
      return "NumPiecesBetweenBishopAndKingOpp";
    }
  };
  class NumPiecesBetweenBishopAndKingAll
    : public NumPiecesBetweenBishopAndKing<2>
  {
  public:
    const std::string name() const
    {
      return "NumPiecesBetweenBishopAndKingAll";
    }
  };

  class NumPiecesBetweenBishopAndKingCombination : public FeaturesOneNonUniq
  {
  public:
    NumPiecesBetweenBishopAndKingCombination()
      // self, opp
      : FeaturesOneNonUniq(9 * 9) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "NumPiecesBetweenBishopAndKingCombination"; }
    size_t maxActive() const { return 2; }
    static void countBetween(const NumEffectState &state,
			     Position king, Piece bishop,
			     int &self, int &opp);
  };
}

#endif /* _GPSSSHOGI_SAMPLE_EVAL_LIB_MAJORPIECE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
