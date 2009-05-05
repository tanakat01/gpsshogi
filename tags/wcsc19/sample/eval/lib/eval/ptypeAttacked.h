/* ptypeAttacked.h
 */
#ifndef _PTYPEATTACKED_H
#define _PTYPEATTACKED_H

#include "eval/pieceFeature.h"
#include "osl/eval/experimental/ptypeAttackedLong.h"
namespace gpsshogi
{
  using namespace osl;

  class PtypeAttacked : public EvalComponent
  {
  public:
    enum { DIM = (PTYPE_MAX+1-PTYPE_PIECE_MIN)*(PTYPE_MAX+1-PTYPE_MIN) };
    PtypeAttacked();
    ~PtypeAttacked();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static int index(Piece, const NumEffectState& state);
    static int index(Ptype self, Ptype attack)
    {
      return (self-PTYPE_PIECE_MIN)*(PTYPE_MAX+1-PTYPE_MIN)+attack;
    }
    const std::string name() const { return "PtypeAttacked"; };
  };

  typedef osl::eval::experimental::PtypeAttackedLong PtypeAttackedLongFeature;
  class PtypeAttackedLong : public PieceFeature<PtypeAttackedLongFeature>
  {
  public:
    PtypeAttackedLong();
    ~PtypeAttackedLong();

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    const std::string name() const { return "PtypeAttackedLong"; };
  };

  class MajorGoldSilverAttacked : public EvalComponent
  {
  private:
    template <Ptype PTYPE>
    int evalOne(const NumEffectState &state) const;
    template <Ptype PTYPE>
    void featureOne(const NumEffectState &state,
		    CArray<int, PTYPE_SIZE * 2> &features) const;
    int index(const NumEffectState &state, Piece piece) const;
  public:
    MajorGoldSilverAttacked() : EvalComponent(PTYPE_SIZE * 2) { }
    ~MajorGoldSilverAttacked() { }
    int eval(const NumEffectState &state) const;

    void features(const NumEffectState &state, double &value,
    		  vector<std::pair<int, double> > &diffs, int offset) const;

    void showSummary(std::ostream &os) const;
    const std::string name() const { return "MajorGoldSilverAttacked"; };
  };

  class NonPawnAttacked : public FeaturesOneNonUniq
  {
  private:
    int index(const NumEffectState &state, Piece piece) const
    {
      const bool has_support = state.hasEffectBy(piece.owner(),
						 piece.position());
      const bool same_turn = state.getTurn() == piece.owner();
      return piece.ptype() + (same_turn ? 0 : PTYPE_SIZE) +
	(has_support ? 0 : PTYPE_SIZE * 2);
    }
  public:
    // turn, with self support
    NonPawnAttacked() : FeaturesOneNonUniq(PTYPE_SIZE * 2 * 2) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "NonPawnAttacked"; }
  };

  class NonPawnAttackedKingRelatve : public FeaturesOneNonUniq
  {
  private:
    int index(const NumEffectState &state, Piece piece, bool attack) const
    {
      const Position king =
	state.getKingPosition(attack ? alt(piece.owner()) : piece.owner());
      const int x_diff = std::abs(piece.position().x() - king.x());
      const int y_diff = (piece.owner() == BLACK ?
			  piece.position().y() - king.y() :
			  king.y() - piece.position().y());
      const bool has_support = state.hasEffectBy(piece.owner(),
						 piece.position());
      const bool same_turn = state.getTurn() == piece.owner();
      return ((piece.ptype() + (same_turn ? 0 : PTYPE_SIZE) +
	       (has_support ? 0 : PTYPE_SIZE * 2)) * 9 + x_diff) * 17 +
	y_diff + 8 + (attack ? 0 : 9792);
    }
  public:
    // turn, with self support, x, y, attack, defense
    NonPawnAttackedKingRelatve()
      : FeaturesOneNonUniq(PTYPE_SIZE * 2 * 2 * 9 * 17 * 2) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "NonPawnAttackedKingRelatve"; }
    size_t maxActive() const { return 160; }
  };

  class NonPawnAttackedPtype : public FeaturesOneNonUniq
  {
  public:
    // ptype, turn, with self support, attacking ptype
    NonPawnAttackedPtype()
      : FeaturesOneNonUniq(PTYPE_SIZE * 2 * 2 * PTYPE_SIZE) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &) const;
    const std::string name() const { return "NonPawnAttackedPtype"; }
  private:
    int index(const NumEffectState &state, Piece piece,
	      Ptype attack_ptype) const
    {
      const bool has_support = state.hasEffectBy(piece.owner(),
						 piece.position());
      const bool same_turn = state.getTurn() == piece.owner();
      return (piece.ptype() + (same_turn ? 0 : PTYPE_SIZE) +
	      (has_support ? 0 : PTYPE_SIZE * 2)) * 16 + attack_ptype;
    }
  };
}
#endif /* _PTYPEATTACKED_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


