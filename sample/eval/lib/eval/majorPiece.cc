#include "eval/majorPiece.h"

int gpsshogi::RookYBase::eval(const NumEffectState &state) const
{
  int result = 0;
  for (int i = PtypeTraits<ROOK>::indexMin;
       i < PtypeTraits<ROOK>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() && isTarget(piece))
    {
      const int y = (piece.owner() == BLACK ? piece.position().y() : 10 - piece.position().y());
      if (piece.owner() == BLACK)
	result += value(y - 1);
      else
	result -= value(y - 1);
    }
  }
  return result;
}

void gpsshogi::
RookYBase::features(const osl::state::NumEffectState &state, double& value,
		    osl::stl::vector<std::pair<int, double> >&diffs,
		    int offset) const
{
  value = 0.0;
  CArray<int, 9> feature_count;
  feature_count.fill(0);
  for (int i = PtypeTraits<ROOK>::indexMin;
       i < PtypeTraits<ROOK>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() && isTarget(piece))
    {
      const int y = (piece.owner() == BLACK ? piece.position().y() : 10 - piece.position().y());
      if (piece.owner() == BLACK)
	++feature_count[y-1];
      else
	--feature_count[y-1];
    }
  }
  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset+i, feature_count[i]));
      value += feature_count[i] * this->value(i);
    }
  }
}

void gpsshogi::
RookYBase::showSummary(std::ostream &os) const
{
  os << name() << std::endl;
  for (size_t i = 0; i < dimension(); ++i)
  {
    os << value(i) << " ";
  }
  os << std::endl;
}
