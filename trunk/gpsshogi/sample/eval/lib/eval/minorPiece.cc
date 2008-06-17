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



bool gpsshogi::PawnAdvance::cantAdvance(const NumEffectState &state,
					const PtypeO ptypeO,
					const Position position) const
{
  assert(getPtype(ptypeO) == PAWN);
  return state.getPieceAt(Board_Table.nextPosition(getOwner(ptypeO),
						   position,
						   U)).isOnBoardByOwner(getOwner(ptypeO));
}

int gpsshogi::PawnAdvance::eval(const NumEffectState &state) const
{
  int count = 0;
  for (int i = PtypeTraits<PAWN>::indexMin;
       i < PtypeTraits<PAWN>::indexLimit; ++i)
  {
    const Piece pawn = state.getPieceOf(i);
    if (pawn.isOnBoard() && !pawn.isPromoted() && cantAdvance(state, pawn))
    {
      if (pawn.owner() == BLACK)
	++count;
      else
	--count;
    }
  }
  return value(0) * count;
}

int gpsshogi::
PawnAdvance::evalWithUpdate(const osl::state::NumEffectState &state,
			    osl::Move moved, int last_value) const
{
  if (moved.ptype() == PAWN)
  {
    if (cantAdvance(state, moved.ptypeO(), moved.to()))
    {
      return last_value + value(0) * (moved.player() == BLACK ? 1 : -1);
    }
  }
  int result = last_value;
  Ptype captured = moved.capturePtype();
  if (captured == PAWN)
  {
    if (cantAdvance(state, moved.capturePtypeO(), moved.to()))
      result += value(0) * (moved.player() == BLACK ? 1 : -1);
  }
  else if (captured != PTYPE_EMPTY)
  {
    const Piece piece = state.getPieceAt(
      Board_Table.nextPosition(alt(moved.player()), moved.to(), D));
    if (piece.isOnBoardByOwner(alt(moved.player())) &&
	piece.ptype() == PAWN)
      result += value(0) * (moved.player() == BLACK ? 1 : -1);
  }
  if (!moved.isDrop())
  {
    const Piece piece = state.getPieceAt(
      Board_Table.nextPosition(moved.player(), moved.from(), D));
    if (piece.isOnBoardByOwner(moved.player()) &&
	piece.ptype() == PAWN)
      result -= value(0) * (moved.player() == BLACK ? 1 : -1);
  }
  {
    const Piece piece = state.getPieceAt(
      Board_Table.nextPosition(moved.player(), moved.to(), D));
    if (piece.isOnBoardByOwner(moved.player()) &&
	piece.ptype() == PAWN)
      result += value(0) * (moved.player() == BLACK ? 1 : -1);
  }
  return result;
}

void gpsshogi::
PawnAdvance::features(const osl::state::NumEffectState &state, double& value,
		      osl::stl::vector<std::pair<int, double> >&diffs,
		      int offset) const
{
  int count = 0;
  for (int i = PtypeTraits<PAWN>::indexMin;
       i < PtypeTraits<PAWN>::indexLimit; ++i)
  {
    const Piece pawn = state.getPieceOf(i);
    if (pawn.isOnBoard() && !pawn.isPromoted() && cantAdvance(state, pawn))
    {
      if (pawn.owner() == BLACK)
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
PawnAdvance::showSummary(std::ostream &os) const
{
  os << "Pawn Advance " << value(0) << std::endl;
}


bool gpsshogi::KnightAdvance::cantAdvance(const NumEffectState &state,
					  const PtypeO ptypeO,
					  const Position position) const
{
  assert(getPtype(ptypeO) == KNIGHT);
  const Position uul = Board_Table.nextPosition(getOwner(ptypeO),
						position,
						UUL);
  const Position uur = Board_Table.nextPosition(getOwner(ptypeO),
						position,
						UUR);
  return ((!uul.isOnBoard() ||
	   state.getPieceAt(uul).isOnBoardByOwner(getOwner(ptypeO))) &&
	  (!uur.isOnBoard() ||
	   state.getPieceAt(uur).isOnBoardByOwner(getOwner(ptypeO))));
}

int gpsshogi::KnightAdvance::eval(const NumEffectState &state) const
{
  int count = 0;
  for (int i = PtypeTraits<KNIGHT>::indexMin;
       i < PtypeTraits<KNIGHT>::indexLimit; ++i)
  {
    const Piece knight = state.getPieceOf(i);
    if (knight.isOnBoard() && !knight.isPromoted() &&
	cantAdvance(state, knight))
    {
      if (knight.owner() == BLACK)
	++count;
      else
	--count;
    }
  }
  return value(0) * count;
}

void gpsshogi::
KnightAdvance::features(const osl::state::NumEffectState &state, double& value,
			osl::stl::vector<std::pair<int, double> >&diffs,
			int offset) const
{
  int count = 0;
  for (int i = PtypeTraits<KNIGHT>::indexMin;
       i < PtypeTraits<KNIGHT>::indexLimit; ++i)
  {
    const Piece knight = state.getPieceOf(i);
    if (knight.isOnBoard() && !knight.isPromoted() &&
	cantAdvance(state, knight))
    {
      if (knight.owner() == BLACK)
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
KnightAdvance::showSummary(std::ostream &os) const
{
  os << "Knight Advance " << value(0) << std::endl;
}
