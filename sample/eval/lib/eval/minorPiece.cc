#include "eval/minorPiece.h"

bool gpsshogi::
SilverRetreat::canRetreat(const osl::state::NumEffectState &state,
			  const osl::Piece silver) const
{
  if (!silver.isOnBoard() || silver.isPromoted())
    return true;

  if (silver.position().y() >= 4 && silver.position().y() <= 6)
  {
    Position dl = Board_Table.nextPosition(silver.owner(),
					   silver.position(), DL);
    Position dr = Board_Table.nextPosition(silver.owner(),
					   silver.position(), DR);
    if ((!dl.isOnBoard() ||
	 state.getPieceAt(dl).isOnBoardByOwner(silver.owner()) ||
	 state.hasEffectBy(alt(silver.owner()), dl)) &&
	(!dr.isOnBoard() ||
	 state.getPieceAt(dr).isOnBoardByOwner(silver.owner()) ||
	 state.hasEffectBy(alt(silver.owner()), dr)))
    {
      return false;
    }
  }
  return true;
}

int gpsshogi::
SilverRetreat::eval(const osl::state::NumEffectState &state) const
{
  int count = 0;
  for (int i = PtypeTraits<SILVER>::indexMin;
       i < PtypeTraits<SILVER>::indexLimit; ++i)
  {
    const Piece silver = state.getPieceOf(i);
    if (!canRetreat(state, silver))
    {
      if (silver.owner() == BLACK)
	++count;
      else
	--count;
    }
  }
  return value(0) * count;
}

void gpsshogi::
SilverRetreat::features(const osl::state::NumEffectState &state, double& value,
			osl::stl::vector<std::pair<int, double> >&diffs,
			int offset) const
{
  int count = 0;
  for (int i = PtypeTraits<SILVER>::indexMin;
       i < PtypeTraits<SILVER>::indexLimit; ++i)
  {
    const Piece silver = state.getPieceOf(i);
    if (!canRetreat(state, silver))
    {
      if (silver.owner() == BLACK)
	++count;
      else
	--count;
    }
  }
  if (count != 0)
  {
    diffs.push_back(std::make_pair(offset, count));
  }
  value = this->value(0) * count;
}

void gpsshogi::
SilverRetreat::showSummary(std::ostream &os) const
{
  os << "Silver retreat " << value(0) << std::endl;
}


bool gpsshogi::
GoldRetreat::canRetreat(const osl::state::NumEffectState &state,
			  const osl::Piece gold) const
{
  if (!gold.isOnBoard())
    return true;

    if (gold.position().y() >= 4 && gold.position().y() <= 6)
    {
      Position d = Board_Table.nextPosition(gold.owner(),
					    gold.position(), D);
      if ((state.getPieceAt(d).isOnBoardByOwner(gold.owner()) ||
	   state.hasEffectBy(alt(gold.owner()), d)))
      {
	return false;
      }
    }
  return true;
}

int gpsshogi::
GoldRetreat::eval(const osl::state::NumEffectState &state) const
{
  int count = 0;
  for (int i = PtypeTraits<GOLD>::indexMin;
       i < PtypeTraits<GOLD>::indexLimit; ++i)
  {
    const Piece gold = state.getPieceOf(i);
    if (!canRetreat(state, gold))
    {
      if (gold.owner() == BLACK)
	++count;
      else
	--count;
    }
  }
  return value(0) * count;
}

void gpsshogi::
GoldRetreat::features(const osl::state::NumEffectState &state, double& value,
			osl::stl::vector<std::pair<int, double> >&diffs,
			int offset) const
{
  int count = 0;
  for (int i = PtypeTraits<GOLD>::indexMin;
       i < PtypeTraits<GOLD>::indexLimit; ++i)
  {
    const Piece gold = state.getPieceOf(i);
    if (!canRetreat(state, gold))
    {
      if (gold.owner() == BLACK)
	++count;
      else
	--count;
    }
  }
  if (count != 0)
  {
    diffs.push_back(std::make_pair(offset, count));
  }
  value = this->value(0) * count;
}

void gpsshogi::
GoldRetreat::showSummary(std::ostream &os) const
{
  os << "Gold retreat " << value(0) << std::endl;
}
