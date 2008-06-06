#include "eval/pin.h"
#include "osl/effect_util/pin.h"
#include "osl/record/csa.h"

#include <iomanip>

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


int gpsshogi::Pin::
index(const Position king, const Piece piece) const
{
  return (piece.ptype() - osl::PTYPE_PIECE_MIN) * 17 * 9 +
    std::abs(king.x() - piece.position().x()) * 17 + 8 +
    (king.y() - piece.position().y()) * (piece.owner() == BLACK ? 1 : -1);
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
    result += value(index(state.getKingPosition<BLACK>(), piece));
  }
  osl::container::PieceMask white_mask =
    osl::effect_util::Pin::make(state, osl::WHITE);
  while (white_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(white_mask.takeOneBit());
    result -= value(index(state.getKingPosition<WHITE>(), piece));
  }
  return result;
}

void gpsshogi::Pin::
features(const osl::state::NumEffectState &state, double& value,
	 osl::stl::vector<std::pair<int, double> >&diffs,
	 int offset) const
{
  value = 0.0;
  osl::misc::CArray<int, DIM> values;
  values.fill(0);
  
  osl::container::PieceMask black_mask =
    osl::effect_util::Pin::make(state, osl::BLACK);
  while (black_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(black_mask.takeOneBit());
    ++values[index(state.getKingPosition<BLACK>(), piece)];
  }
  osl::container::PieceMask white_mask =
    osl::effect_util::Pin::make(state, osl::WHITE);
  while (white_mask.any())
  {
    const osl::Piece piece = state.getPieceOf(white_mask.takeOneBit());
    --values[index(state.getKingPosition<WHITE>(), piece)];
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
  os << "Pin done" << std::endl;
}

void gpsshogi::Pin::showAll(std::ostream &os) const
{
  for (int i = osl::PTYPE_PIECE_MIN; i <= osl::PTYPE_MAX; ++i) {
    osl::Ptype ptype = static_cast<osl::Ptype>(i);
    os << ptype << std::endl;
    for (int y = 0; y <= 16; ++y)
    {
      for (int x = 0; x <= 8; ++x)
      {
	const int distance = x * 17 + y;
	os << std::setw(5) << value((ptype - osl::PTYPE_PIECE_MIN) * 17 * 9  +
				    distance);
      }
      os << std::endl;
    }
  }
}
