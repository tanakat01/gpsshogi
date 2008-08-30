#include "eval/majorPiece.h"

template <osl::Ptype MajorPiece>
int gpsshogi::MajorPieceYBase<MajorPiece>::eval(const NumEffectState &state) const
{
  int result = 0;
  for (int i = PtypeTraits<MajorPiece>::indexMin;
       i < PtypeTraits<MajorPiece>::indexLimit;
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

template <osl::Ptype MajorPiece>
void gpsshogi::
MajorPieceYBase<MajorPiece>::features(const osl::state::NumEffectState &state, double& value,
		    osl::stl::vector<std::pair<int, double> >&diffs,
		    int offset) const
{
  value = 0.0;
  CArray<int, 9> feature_count;
  feature_count.fill(0);
  for (int i = PtypeTraits<MajorPiece>::indexMin;
       i < PtypeTraits<MajorPiece>::indexLimit;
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

template <osl::Ptype MajorPiece>
void gpsshogi::
MajorPieceYBase<MajorPiece>::showSummary(std::ostream &os) const
{
  os << name() << std::endl;
  for (size_t i = 0; i < dimension(); ++i)
  {
    os << value(i) << " ";
  }
  os << std::endl;
}

int gpsshogi::RookPawn::eval(const NumEffectState &state) const
{
  int result = 0;
  for (int i = PtypeTraits<ROOK>::indexMin;
       i < PtypeTraits<ROOK>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() && !piece.position().canPromote(piece.owner()) &&
	!state.isPawnMaskSet(piece.owner(), piece.position().x()))
    {
      if (piece.owner() == BLACK)
	result += value(0);
      else
	result -= value(0);
    }
  }
  return result;
}

void gpsshogi::RookPawn::features(
  const osl::state::NumEffectState &state,
  double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  int count = 0;
  value = 0.0;
  for (int i = PtypeTraits<ROOK>::indexMin;
       i < PtypeTraits<ROOK>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() && !piece.position().canPromote(piece.owner()) &&
	!state.isPawnMaskSet(piece.owner(), piece.position().x()))
    {
      if (piece.owner() == BLACK)
	++count;
      else
	--count;
    }
  }
  if (count != 0)
  {
    value += count * this->value(0);
    diffs.push_back(std::make_pair(offset, count));
  }
}

void gpsshogi::RookPawn::showSummary(std::ostream &os) const
{
  os << name() << " " << value(0) << std::endl;
}

int gpsshogi::AllMajor::eval(const NumEffectState &state) const
{
  int black_major_count = 0;
  for (int i = PtypeTraits<ROOK>::indexMin;
       i < PtypeTraits<ROOK>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.owner() == BLACK)
      ++black_major_count;
  }
  for (int i = PtypeTraits<BISHOP>::indexMin;
       i < PtypeTraits<BISHOP>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.owner() == BLACK)
      ++black_major_count;
  }
  if (black_major_count == 0)
    return -value(0);
  else if (black_major_count == 4)
    return value(0);

  return 0;
}

void gpsshogi::AllMajor::features(
  const osl::state::NumEffectState &state,
  double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  int black_major_count = 0;
  for (int i = PtypeTraits<ROOK>::indexMin;
       i < PtypeTraits<ROOK>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.owner() == BLACK)
      ++black_major_count;
  }
  for (int i = PtypeTraits<BISHOP>::indexMin;
       i < PtypeTraits<BISHOP>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.owner() == BLACK)
      ++black_major_count;
  }
  if (black_major_count == 0)
  {
    diffs.push_back(std::make_pair(offset, -1));
    value -= this->value(0);
  }
  else if (black_major_count == 4)
  {
    diffs.push_back(std::make_pair(offset, 1));
    value += this->value(0);
  }
}

void gpsshogi::AllMajor::showSummary(std::ostream &os) const
{
  os << name() << " " << value(0) << std::endl;
}

namespace gpsshogi
{
  template class MajorPieceYBase<ROOK>;
  template class MajorPieceYBase<BISHOP>;
}
