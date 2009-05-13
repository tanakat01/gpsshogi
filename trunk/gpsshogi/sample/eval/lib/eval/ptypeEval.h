/* ptypeEval.h
 */
#ifndef _PTYPE_EVAL_H
#define _PTYPE_EVAL_H

#include "eval/eval.h"
#include "eval/indexCache.h"

namespace gpsshogi
{
  using namespace osl;

  class PtypeCount : public FeaturesOneNonUniq
  {
  public:
    PtypeCount() : FeaturesOneNonUniq(160) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeCount"; }
    void showAllOne(const Weights&,
		    int n,
		    std::ostream &os) const;
  };


  class PtypeCountXY : public FeaturesOneNonUniq
  {
  public:
    // x, x board, y, y board
    PtypeCountXY() : FeaturesOneNonUniq(160 * (9 + 5)) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeCountXY"; }
    void showAllOne(const Weights&,
		    int n,
		    std::ostream &os) const;
  };

  class PtypeCountXYAttack : public FeaturesOneNonUniq
  {
  public:
    // x, x board, y, y board
    PtypeCountXYAttack() : FeaturesOneNonUniq(160 * (9 + 5)) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeCountXYAttack"; }
    void showAllOne(const Weights&,
		    int n,
		    std::ostream &os) const;
  };

  class PtypeYPawnY : public FeaturesOneNonUniq
  {
  public:
    PtypeYPawnY() : FeaturesOneNonUniq(9 * PTYPE_SIZE * 10) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeYPawnY"; }
  private:
    int index(Player player, Ptype ptype, int y, int pawn_y) const
    {
      if (player == WHITE)
      {
	y = 10 - y;
	pawn_y = (10 - pawn_y) % 10;
      }
      return pawn_y + 10 * (y - 1 + 9 * ptype);
    }
  };

  class PtypeCombination : public FeaturesOneNonUniq
  {
  public:
    PtypeCombination() : FeaturesOneNonUniq(1 << 13) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeCombination"; }
    size_t maxActive() const { return 2; }
  private:
    template <Ptype PTYPE, int INDEX>
    void updatePtype(const NumEffectState &state, CArray<int, 2> &ptypes) const
    {
      for (int i = PtypeTraits<PTYPE>::indexMin;
	   i < PtypeTraits<PTYPE>::indexLimit; ++i)
      {
	const Piece p = state.getPieceOf(i);
	const int index = INDEX - (p.isPromoted() ? 6 : 0);
	ptypes[p.owner()] |= (1 << index);
      }
    }
  };

  class PtypeCombinationY : public FeaturesOneNonUniq
  {
  public:
    PtypeCombinationY() : FeaturesOneNonUniq((1 << 13) * 9) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeCombinationY"; }
    size_t maxActive() const { return 2; }
  private:
    template <Ptype PTYPE, int INDEX>
    void updatePtype(const NumEffectState &state, CArray<int, 2> &ptypes) const
    {
      for (int i = PtypeTraits<PTYPE>::indexMin;
	   i < PtypeTraits<PTYPE>::indexLimit; ++i)
      {
	const Piece p = state.getPieceOf(i);
	const int index = INDEX - (p.isPromoted() ? 6 : 0);
	ptypes[p.owner()] |= (1 << index);
      }
    }
  };

  class PtypeCombinationOnBoard : public FeaturesOneNonUniq
  {
  public:
    PtypeCombinationOnBoard() : FeaturesOneNonUniq(1 << 13) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeCombinationOnBoard"; }
    size_t maxActive() const { return 2; }
  private:
    template <Ptype PTYPE, int INDEX>
    void updatePtype(const NumEffectState &state, CArray<int, 2> &ptypes) const
    {
      for (int i = PtypeTraits<PTYPE>::indexMin;
	   i < PtypeTraits<PTYPE>::indexLimit; ++i)
      {
	const Piece p = state.getPieceOf(i);
	if (!p.isOnBoard())
	  continue;
	const int index = INDEX - (p.isPromoted() ? 6 : 0);
	ptypes[p.owner()] |= (1 << index);
      }
    }
  };

  class PtypeCombinationOnBoardY : public FeaturesOneNonUniq
  {
  public:
    PtypeCombinationOnBoardY() : FeaturesOneNonUniq((1 << 13) * 9) { }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication>&diffs) const;
    const std::string name() const { return "PtypeCombinationOnBoardY"; }
    size_t maxActive() const { return 2; }
  private:
    template <Ptype PTYPE, int INDEX>
    void updatePtype(const NumEffectState &state, CArray<int, 2> &ptypes) const
    {
      for (int i = PtypeTraits<PTYPE>::indexMin;
	   i < PtypeTraits<PTYPE>::indexLimit; ++i)
      {
	const Piece p = state.getPieceOf(i);
	if (!p.isOnBoard())
	  continue;
	const int index = INDEX - (p.isPromoted() ? 6 : 0);
	ptypes[p.owner()] |= (1 << index);
      }
    }
  };
}

#endif // _PTYPE_EVAL_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
