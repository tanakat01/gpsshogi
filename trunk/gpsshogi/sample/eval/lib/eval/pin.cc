#include "eval/pin.h"
#include "eval/indexCache.h"
#include "osl/effect_util/pin.h"
#include "osl/record/csa.h"

gpsshogi::SimplePin::SimplePin() : EvalComponent(osl::PTYPE_SIZE)
{
}

int gpsshogi::SimplePin::
eval(const osl::state::NumEffectState &state) const
{
  int result = 0;
  osl::container::PieceMask black_mask =
    osl::effect_util::Pin::make(state, osl::BLACK);
  while (black_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(black_mask.takeOneBit());
    result += value(piece.ptype());
  }
  osl::container::PieceMask white_mask =
    osl::effect_util::Pin::make(state, osl::WHITE);
  while (white_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(white_mask.takeOneBit());
    result -= value(piece.ptype());
  }
  return result;
}

void gpsshogi::SimplePin::
featuresNonUniq(const osl::state::NumEffectState &state, 
	 index_list_t &diffs,
	 int offset) const
{
  osl::misc::CArray<int, PTYPE_SIZE> values;
  values.fill(0);
  
  osl::container::PieceMask black_mask =
    osl::effect_util::Pin::make(state, osl::BLACK);
  while (black_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(black_mask.takeOneBit());
    ++values[piece.ptype()];
  }
  osl::container::PieceMask white_mask =
    osl::effect_util::Pin::make(state, osl::WHITE);
  while (white_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(white_mask.takeOneBit());
    --values[piece.ptype()];
  }
  for (size_t i = 0; i < values.size(); ++i)
  {
    if (values[i] != 0)
    {
      diffs.add(i+offset, values[i]);
    }
  }
}

void gpsshogi::
SimplePin::showSummary(std::ostream& os) const
{
  for (size_t i = 0; i < dimension(); ++i) {
    const Ptype ptype = static_cast<Ptype>(i);
    if (! isPiece(ptype))
      continue;
    os << osl::record::csa::show(ptype) << " " << value(i) << "  ";
  }
  os << std::endl;
}


template <int DIM, class IndexFunc>
osl::MultiInt gpsshogi::PinBase<DIM, IndexFunc>::
eval(const osl::state::NumEffectState &state, const MultiWeights& weights) const
{
  MultiInt result;
  osl::container::PieceMask black_mask = state.pin(BLACK);
  while (black_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(black_mask.takeOneBit());
    result += weights.value(f(state.getKingPosition<BLACK>(), piece));
  }
  osl::container::PieceMask white_mask = state.pin(WHITE);
  while (white_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(white_mask.takeOneBit());
    result -= weights.value(f(state.getKingPosition<WHITE>(), piece));
  }
  return result;
}

template <int DIM, class IndexFunc>
void gpsshogi::PinBase<DIM, IndexFunc>::
featuresNonUniq(const osl::state::NumEffectState &state, 
	 index_list_t&values,
	 int offset) const
{
  osl::container::PieceMask black_mask = state.pin(BLACK);
  while (black_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(black_mask.takeOneBit());
    const int idx = f(state.getKingPosition<BLACK>(), piece);
    values.add(offset + idx, 1);
  }
  osl::container::PieceMask white_mask = state.pin(WHITE);
  while (white_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(white_mask.takeOneBit());
    const int idx = f(state.getKingPosition<WHITE>(), piece);
    values.add(offset + idx, -1);
  }
}

template <int DIM, class IndexFunc>
void gpsshogi::
PinBase<DIM, IndexFunc>::showSummary(std::ostream& os, const MultiWeights&) const
{
  os << name() << " done" << std::endl;
}

namespace gpsshogi
{
  template class PinBase<2142, PinF>;
  template class PinBase<10206, PinYF>;
}
