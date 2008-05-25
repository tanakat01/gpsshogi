#include "eval/pin.h"
#include "osl/effect_util/pin.h"
#include "osl/record/csa.h"

gpsshogi::Pin::Pin() : EvalComponent(osl::PTYPE_SIZE)
{
}

int gpsshogi::Pin::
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

void gpsshogi::Pin::
features(const osl::state::NumEffectState &state, double& value,
	 osl::stl::vector<std::pair<int, double> >&diffs,
	 int offset) const
{
  value = 0.0;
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
      diffs.push_back(std::make_pair(i+offset, values[i]));
      value += this->value(i) * values[i];
    }
  }
}

void gpsshogi::
Pin::showSummary(std::ostream& os) const
{
  for (size_t i = 0; i < dimension(); ++i) {
    const Ptype ptype = static_cast<Ptype>(i);
    if (! isPiece(ptype))
      continue;
    os << osl::record::csa::show(ptype) << " " << value(i) << "  ";
  }
  os << std::endl;
}
