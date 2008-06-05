#include "eval/pieceStand.h"


int gpsshogi::SimplePieceStand::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  osl::Ptype captured = moved.capturePtype();
  if (moved.isDrop())
  {
    for (size_t i = 0; i < osl::PieceStand::order.size(); ++i) {
      if (osl::PieceStand::order[i] == moved.ptype())
	return last_value - (this->value(i) * (moved.player() == osl::BLACK ? 1 : - 1));
    }
  }
  else if (osl::isPiece(captured))
  {
    for (size_t i = 0; i < osl::PieceStand::order.size(); ++i) {
      if (osl::PieceStand::order[i] == osl::unpromote(captured))
	return last_value + (this->value(i) * (moved.player() == osl::BLACK ? 1 : - 1));
    }
  }
  else
    return last_value;

  abort();
}

int gpsshogi::SimplePieceStand::eval(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i) {
    result += this->value(i) *
      (state.countPiecesOnStand(osl::BLACK, osl::PieceStand::order[i]) -
       state.countPiecesOnStand(osl::WHITE, osl::PieceStand::order[i]));
  }
  return result;
}

void gpsshogi::SimplePieceStand::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i) {
    const int count =
      (state.countPiecesOnStand(osl::BLACK, osl::PieceStand::order[i]) -
       state.countPiecesOnStand(osl::WHITE, osl::PieceStand::order[i]));
    if (count != 0) {
      value += this->value(i) * count;
      diffs.push_back(std::make_pair(offset + i, count));
    }
  }
}

void gpsshogi::SimplePieceStand::showSummary(std::ostream &os) const
{
  os << "Stand ";
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i) {
    os << this->value(i) << " ";
  }
  os << std::endl;
}

