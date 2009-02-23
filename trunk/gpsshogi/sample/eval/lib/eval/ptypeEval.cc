/* ptypeEval.cc
 */
#include "eval/ptypeEval.h"
#include <ext/hash_map>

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
	const int index = unpromote(ptype) + isPromoted(ptype) ? 40 : 0 +
	  count[i][j] - 1;
	diffs.add(index, i == playerToIndex(BLACK) ? 1 : -1);
      }
      if (board_count[i][j] != 0)
      {
	const Ptype ptype = static_cast<Ptype>(j);
	const int index = unpromote(ptype) + isPromoted(ptype) ? 40 : 0 +
	  board_count[i][j] - 1 + 80;
	diffs.add(index, i == playerToIndex(BLACK) ? 1 : -1);
      }
    }
  }
}
