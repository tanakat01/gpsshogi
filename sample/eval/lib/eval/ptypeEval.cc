/* ptypeEval.cc
 */
#include "eval/ptypeEval.h"

void gpsshogi::PtypeCount::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray2d<int, 2, PTYPE_SIZE> count;
  CArray2d<int, 2, PTYPE_SIZE> board_count;
  count.fill(0);
  board_count.fill(0);
  for (int i = 0; i < Piece::SIZE; ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.ptype() == KING)
    {
      continue;
    }
    ++count[piece.owner()][piece.ptype()];
    if (piece.isOnBoard())
    {
      ++board_count[piece.owner()][piece.ptype()];
    }
  }
  for (int i = 0; i < 2; ++i)
  {
    for (int j = 0; j < PTYPE_SIZE; ++j)
    {
      if (count[i][j] != 0)
      {
	const Ptype ptype = static_cast<Ptype>(j);
	const int index = Ptype_Table.getIndexMin(unpromote(ptype)) +
	  (isPromoted(ptype) ? 40 : 0) +
	  count[i][j] - 1;
	diffs.add(index, i == playerToIndex(BLACK) ? 1 : -1);
      }
      if (board_count[i][j] != 0)
      {
	const Ptype ptype = static_cast<Ptype>(j);
	const int index = Ptype_Table.getIndexMin(unpromote(ptype)) +
	  (isPromoted(ptype) ? 40 : 0) +
	  board_count[i][j] - 1 + 80;
	diffs.add(index, i == playerToIndex(BLACK) ? 1 : -1);
      }
    }
  }
}

void gpsshogi::PtypeCountXY::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray2d<int, 2, PTYPE_SIZE> count;
  CArray2d<int, 2, PTYPE_SIZE> board_count;
  count.fill(0);
  board_count.fill(0);
  for (int i = 0; i < Piece::SIZE; ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.ptype() == KING)
    {
      continue;
    }
    ++count[piece.owner()][piece.ptype()];
    if (piece.isOnBoard())
    {
      ++board_count[piece.owner()][piece.ptype()];
    }
  }
  CArray<int, 2> kings_x = {{ state.getKingPosition<BLACK>().x(),
			      state.getKingPosition<WHITE>().x() }};
  CArray<int, 2> kings_y = {{ state.getKingPosition<BLACK>().y(),
			      10 - state.getKingPosition<WHITE>().y() }};
  if (kings_x[0] > 5)
    kings_x[0] = 10 - kings_x[0];
  if (kings_x[1] > 5)
    kings_x[1] = 10 - kings_x[1];
  for (int i = 0; i < 2; ++i)
  {
    const int x = kings_x[i];
    const int y = kings_y[i];
    for (int j = 0; j < PTYPE_SIZE; ++j)
    {
      if (count[i][j] != 0)
      {
	const Ptype ptype = static_cast<Ptype>(j);
	const int index_x = x - 1 + 5 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   count[i][j] - 1);
	const int index_y = y - 1 + 9 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   count[i][j] - 1) + 800;
	diffs.add(index_x, i == playerToIndex(BLACK) ? 1 : -1);
	diffs.add(index_y, i == playerToIndex(BLACK) ? 1 : -1);
      }
      if (board_count[i][j] != 0)
      {
	const Ptype ptype = static_cast<Ptype>(j);
	const int index_x = x - 1 + 5 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   board_count[i][j] - 1) + 400;
	const int index_y = y - 1 + 9 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   board_count[i][j] - 1) + 720 + 800;
	diffs.add(index_x, i == playerToIndex(BLACK) ? 1 : -1);
	diffs.add(index_y, i == playerToIndex(BLACK) ? 1 : -1);
      }
    }
  }
}

void gpsshogi::PtypeCountXYAttack::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray2d<int, 2, PTYPE_SIZE> count;
  CArray2d<int, 2, PTYPE_SIZE> board_count;
  count.fill(0);
  board_count.fill(0);
  for (int i = 0; i < Piece::SIZE; ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.ptype() == KING)
    {
      continue;
    }
    ++count[piece.owner()][piece.ptype()];
    if (piece.isOnBoard())
    {
      ++board_count[piece.owner()][piece.ptype()];
    }
  }
  CArray<int, 2> kings_x = {{ state.getKingPosition<WHITE>().x(),
			      state.getKingPosition<BLACK>().x() }};
  CArray<int, 2> kings_y = {{ 10 - state.getKingPosition<WHITE>().y(),
			      state.getKingPosition<BLACK>().y() }};
  if (kings_x[0] > 5)
    kings_x[0] = 10 - kings_x[0];
  if (kings_x[1] > 5)
    kings_x[1] = 10 - kings_x[1];
  for (int i = 0; i < 2; ++i)
  {
    const int x = kings_x[i];
    const int y = kings_y[i];
    for (int j = 0; j < PTYPE_SIZE; ++j)
    {
      if (count[i][j] != 0)
      {
	const Ptype ptype = static_cast<Ptype>(j);
	const int index_x = x - 1 + 5 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   count[i][j] - 1);
	const int index_y = y - 1 + 9 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   count[i][j] - 1) + 800;
	diffs.add(index_x, i == playerToIndex(BLACK) ? 1 : -1);
	diffs.add(index_y, i == playerToIndex(BLACK) ? 1 : -1);
      }
      if (board_count[i][j] != 0)
      {
	const Ptype ptype = static_cast<Ptype>(j);
	const int index_x = x - 1 + 5 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   board_count[i][j] - 1) + 400;
	const int index_y = y - 1 + 9 *
	  (Ptype_Table.getIndexMin(unpromote(ptype)) + (isPromoted(ptype) ? 40 : 0) +
	   board_count[i][j] - 1) + 720 + 800;
	diffs.add(index_x, i == playerToIndex(BLACK) ? 1 : -1);
	diffs.add(index_y, i == playerToIndex(BLACK) ? 1 : -1);
      }
    }
  }
}

void gpsshogi::PtypeYPawnY::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray2d<int, 2, 9> pawn_y;
  pawn_y.fill(0);
  for (int i = PtypeTraits<PAWN>::indexMin;
       i < PtypeTraits<PAWN>::indexLimit;
       ++i)
  {
    const Piece pawn = state.getPieceOf(i);
    if (!pawn.isOnBoard() || pawn.isPromoted())
      continue;
    pawn_y[pawn.owner()][pawn.position().x() - 1] = pawn.position().y();
  }

  for (int i = 0; i < Piece::SIZE; ++i)
  {
    const Piece piece = state.getPieceOf(i);
    // only skip pawn, not ppawns
    if (piece.ptype() == PAWN)
      continue;
    if (!piece.isOnBoard())
      continue;
    diffs.add(index(piece.owner(), piece.ptype(), piece.position().y(),
		    pawn_y[piece.owner()][piece.position().x() - 1]),
	      piece.owner() == BLACK ? 1 : -1);
  }
}

void gpsshogi::PtypeCombination::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray<int, 2> ptypes;
  ptypes.fill(0);
  updatePtype<PAWN, 12>(state, ptypes);
  updatePtype<LANCE, 11>(state, ptypes);
  updatePtype<KNIGHT, 10>(state, ptypes);
  updatePtype<SILVER, 9>(state, ptypes);
  updatePtype<BISHOP, 8>(state, ptypes);
  updatePtype<ROOK, 7>(state, ptypes);
  updatePtype<GOLD, 0>(state, ptypes);
  if (ptypes[0] == ptypes[1])
    return;

  diffs.add(ptypes[0], 1);
  diffs.add(ptypes[1], -1);
}

void gpsshogi::PtypeCombinationY::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray<int, 2> ptypes;
  ptypes.fill(0);
  updatePtype<PAWN, 12>(state, ptypes);
  updatePtype<LANCE, 11>(state, ptypes);
  updatePtype<KNIGHT, 10>(state, ptypes);
  updatePtype<SILVER, 9>(state, ptypes);
  updatePtype<BISHOP, 8>(state, ptypes);
  updatePtype<ROOK, 7>(state, ptypes);
  updatePtype<GOLD, 0>(state, ptypes);

  diffs.add((state.getKingPosition<BLACK>().y() - 1) * (1 << 13) + ptypes[0],
	    1);
  diffs.add((9 - state.getKingPosition<WHITE>().y()) * (1 << 13) + ptypes[1],
	    -1);
}

void gpsshogi::PtypeCombinationOnBoard::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray<int, 2> ptypes;
  ptypes.fill(0);
  updatePtype<PAWN, 12>(state, ptypes);
  updatePtype<LANCE, 11>(state, ptypes);
  updatePtype<KNIGHT, 10>(state, ptypes);
  updatePtype<SILVER, 9>(state, ptypes);
  updatePtype<BISHOP, 8>(state, ptypes);
  updatePtype<ROOK, 7>(state, ptypes);
  updatePtype<GOLD, 0>(state, ptypes);
  if (ptypes[0] == ptypes[1])
    return;

  diffs.add(ptypes[0], 1);
  diffs.add(ptypes[1], -1);
}


void gpsshogi::PtypeCombinationOnBoardY::
featuresOneNonUniq(const NumEffectState &state,
		   IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  CArray<int, 2> ptypes;
  ptypes.fill(0);
  updatePtype<PAWN, 12>(state, ptypes);
  updatePtype<LANCE, 11>(state, ptypes);
  updatePtype<KNIGHT, 10>(state, ptypes);
  updatePtype<SILVER, 9>(state, ptypes);
  updatePtype<BISHOP, 8>(state, ptypes);
  updatePtype<ROOK, 7>(state, ptypes);
  updatePtype<GOLD, 0>(state, ptypes);

  diffs.add((state.getKingPosition<BLACK>().y() - 1) * (1 << 13) + ptypes[0],
	    1);
  diffs.add((9 - state.getKingPosition<WHITE>().y()) * (1 << 13) + ptypes[1],
	    -1);
}
