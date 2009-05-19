#include "eval/pieceStand.h"
#include "eval/indexCache.h"
#include "eval/minorPiece.h"
#include "osl/checkmate/king8Info.h"

#ifdef USE_OLD_FEATURE
int gpsshogi::SimplePieceStand::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  if (moved.isPass())
    return last_value;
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
#endif

int gpsshogi::PieceStand::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  if (moved.isPass())
    return last_value;
  osl::Ptype captured = moved.capturePtype();
  if (moved.isDrop())
  {
    int count = state.countPiecesOnStand(moved.player(), moved.ptype()) + 1;
    return last_value -
      value(Ptype_Table.getIndexMin(moved.ptype()) + count - 1) *
      (moved.player() == BLACK ? 1 : -1);
  }
  else if (captured != PTYPE_EMPTY)
  {
    Ptype ptype = unpromote(captured);
    int count = state.countPiecesOnStand(moved.player(), ptype);
    return last_value +
      value(Ptype_Table.getIndexMin(ptype) + count - 1) *
      (moved.player() == BLACK ? 1 : -1);
  }
  else
    return last_value;
}

int gpsshogi::PieceStand::eval(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    const Ptype ptype = osl::PieceStand::order[i];
    const int black_count =
      state.countPiecesOnStand(osl::BLACK, osl::PieceStand::order[i]);
    const int white_count =
      state.countPiecesOnStand(osl::WHITE, osl::PieceStand::order[i]);
    for (int j = 0; j < black_count; ++j)
    {
      result += value(Ptype_Table.getIndexMin(ptype) + j);
    }
    for (int j = 0; j < white_count; ++j)
    {
      result -= value(Ptype_Table.getIndexMin(ptype) + j);
    }
  }
  return result;
}

void gpsshogi::PieceStand::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  const CArray<Ptype,8> order = {{ PAWN, KNIGHT, SILVER, GOLD, KING, LANCE, BISHOP, ROOK }};

  for (size_t i = 0; i < order.size(); ++i)
  {
    const Ptype ptype = order[i];
    const int black_count =
      state.countPiecesOnStand(osl::BLACK, ptype);
    const int white_count =
      state.countPiecesOnStand(osl::WHITE, ptype);
    if (black_count > white_count)
    {
      for (int j = white_count; j < black_count; ++j)
      {
	const int index = Ptype_Table.getIndexMin(ptype) + j;
	value += this->value(index);
	diffs.push_back(std::make_pair(offset + index, 1));
      }
    }
    else if (black_count < white_count)
    {
      for (int j = black_count; j < white_count; ++j)
      {
	const int index = Ptype_Table.getIndexMin(ptype) + j;
	value -= this->value(index);
	diffs.push_back(std::make_pair(offset + index, -1));
      }
    }
  }
}

void gpsshogi::PieceStand::showSummary(std::ostream &os) const
{
  os << "Stand ";
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    Ptype ptype = osl::PieceStand::order[i];
    os << ptype << " ";
    for (int j = Ptype_Table.getIndexMin(ptype);
	 j < Ptype_Table.getIndexLimit(ptype);
	 ++j)
    {
      os << this->value(j) << " ";
    }
    os << std::endl;
  }
}


int gpsshogi::NonPawnPieceStand::eval(
  const osl::state::NumEffectState &state) const
{
  int black_total = 0;
  int white_total = 0;
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    const Ptype ptype = osl::PieceStand::order[i];
    if (ptype == PAWN)
      continue;
    black_total +=
      state.countPiecesOnStand(osl::BLACK, ptype);
    white_total +=
      state.countPiecesOnStand(osl::WHITE, ptype);
  }
  return value(black_total) - value(white_total);
}

void gpsshogi::NonPawnPieceStand::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  int black_total = 0;
  int white_total = 0;
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    const Ptype ptype = osl::PieceStand::order[i];
    if (ptype == PAWN)
      continue;
    black_total += 
      state.countPiecesOnStand(osl::BLACK, ptype);
    white_total += 
      state.countPiecesOnStand(osl::WHITE, ptype);
  }
  if (black_total != white_total)
  {
    value += this->value(black_total);
    value -= this->value(white_total);
    if (black_total < white_total) 
    {
      diffs.push_back(std::make_pair(offset + black_total, 1));
      diffs.push_back(std::make_pair(offset + white_total, -1));
    }
    else 
    {
      diffs.push_back(std::make_pair(offset + white_total, -1));
      diffs.push_back(std::make_pair(offset + black_total, 1));
    }
  }
}

void gpsshogi::NonPawnPieceStand::showSummary(std::ostream &os) const
{
  os << name();
  for (size_t i = 0; i < dimension(); ++i)
  {
    os << " " << value(i);
    if (i != 0 && i % 5 == 0)
      os << std::endl;
  }
  os << std::endl;
}


void gpsshogi::
NonPawnPieceStandCombination::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  const int black_index = index(state.countPiecesOnStand<ROOK>(BLACK),
				state.countPiecesOnStand<BISHOP>(BLACK),
				state.countPiecesOnStand<GOLD>(BLACK),
				state.countPiecesOnStand<SILVER>(BLACK),
				state.countPiecesOnStand<KNIGHT>(BLACK),
				state.countPiecesOnStand<LANCE>(BLACK));
  const int white_index = index(state.countPiecesOnStand<ROOK>(WHITE),
				state.countPiecesOnStand<BISHOP>(WHITE),
				state.countPiecesOnStand<GOLD>(WHITE),
				state.countPiecesOnStand<SILVER>(WHITE),
				state.countPiecesOnStand<KNIGHT>(WHITE),
				state.countPiecesOnStand<LANCE>(WHITE));
  if (black_index != white_index)
  {
    diffs.add(black_index, 1);
    diffs.add(white_index, -1);
  }
}

void gpsshogi::
CanCheckNonPawnPieceStandCombination::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>&diffs) const
{
  int black_index = -1;

  const King8Info white_king = state.king8Info(WHITE);
  if (KnightCheck::canCheck(state, state.getKingPiece<WHITE>()) ||
      white_king.dropCandidate() != 0 || white_king.moveCandidate() != 0)
  {
    black_index = index(state.countPiecesOnStand<ROOK>(BLACK),
			state.countPiecesOnStand<BISHOP>(BLACK),
			state.countPiecesOnStand<GOLD>(BLACK),
			state.countPiecesOnStand<SILVER>(BLACK),
			state.countPiecesOnStand<KNIGHT>(BLACK),
			state.countPiecesOnStand<LANCE>(BLACK));
  }
  int white_index = -1;
  const King8Info black_king = state.king8Info(BLACK);
  if (KnightCheck::canCheck(state, state.getKingPiece<BLACK>()) ||
      black_king.dropCandidate() != 0 || black_king.moveCandidate() != 0)
  {
    white_index = index(state.countPiecesOnStand<ROOK>(WHITE),
			state.countPiecesOnStand<BISHOP>(WHITE),
			state.countPiecesOnStand<GOLD>(WHITE),
			state.countPiecesOnStand<SILVER>(WHITE),
			state.countPiecesOnStand<KNIGHT>(WHITE),
			state.countPiecesOnStand<LANCE>(WHITE));
  }
  if (black_index != white_index)
  {
    if (black_index != -1)
      diffs.add(black_index, 1);
    if (white_index != -1)
      diffs.add(white_index, -1);
  }
}

void gpsshogi::
NonPawnPieceStandTurn::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication>& feature_count) const
{
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    const Ptype ptype = osl::PieceStand::order[i];
    if (ptype == PAWN)
      continue;
    const int black_count =
      state.countPiecesOnStand(osl::BLACK, osl::PieceStand::order[i]);
    const int white_count =
      state.countPiecesOnStand(osl::WHITE, osl::PieceStand::order[i]);
    for (int j = 0; j < black_count; ++j)
    {
      feature_count.add(index(BLACK, state.getTurn(), ptype, j), 1);
    }
    for (int j = 0; j < white_count; ++j)
    {
      feature_count.add(index(WHITE, state.getTurn(), ptype, j), -1);
    }
  }
}

void gpsshogi::NonPawnPieceStandTurn::showSummary(const Weights& w, std::ostream &os) const
{
  os << "Stand (not your turn)";
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    Ptype ptype = osl::PieceStand::order[i];
    if (ptype == PAWN)
      continue;
    os << ptype << " ";
    for (int j = Ptype_Table.getIndexMin(ptype);
	 j < Ptype_Table.getIndexLimit(ptype);
	 ++j)
    {
      os << w.value(j - 18) << " ";
    }
    os << std::endl;
  }
  os << "Stand (your turn)";
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    Ptype ptype = osl::PieceStand::order[i];
    if (ptype == PAWN)
      continue;
    os << ptype << " ";
    for (int j = Ptype_Table.getIndexMin(ptype);
	 j < Ptype_Table.getIndexLimit(ptype);
	 ++j)
    {
      os << w.value(j - 18 + 22) << " ";
    }
    os << std::endl;
  }
}

void gpsshogi::PieceStandY::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  const CArray<Position,2> kings = {{ 
      state.getKingPosition(BLACK),
      state.getKingPosition(WHITE),
    }};
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    const Ptype ptype = osl::PieceStand::order[i];
    const int black_count =
      state.countPiecesOnStand(osl::BLACK, osl::PieceStand::order[i]);
    const int white_count =
      state.countPiecesOnStand(osl::WHITE, osl::PieceStand::order[i]);
    for (int j = 0; j < black_count; ++j)
    {
      features.add(index(ptype, BLACK, kings[WHITE], j, true), 1);
      features.add(index(ptype, BLACK, kings[BLACK], j, false), 1);
    }
    for (int j = 0; j < white_count; ++j)
    {
      features.add(index(ptype, WHITE, kings[BLACK], j, true), -1);
      features.add(index(ptype, WHITE, kings[WHITE], j, false), -1);
    }
  }
}

void gpsshogi::PieceStandY::showAllOne(const Weights &weights,
				       int n, std::ostream &os) const
{
  os << name() << " " << n << std::endl
     << "Attack" << std::endl;
  for (int y = 0; y < 9; ++y)
  {
    os << "Y: " << y + 1 << std::endl;
    for (int i = PTYPE_MIN; i <= PTYPE_MAX; ++i)
    {
      const Ptype ptype = static_cast<Ptype>(i);
      if (!isPiece(ptype) || isPromoted(ptype))
	continue;
      os << ptype << " ";
      for (int j = Ptype_Table.getIndexMin(unpromote(ptype));
	   j < Ptype_Table.getIndexLimit(unpromote(ptype)); ++j)
      {
	os << " " << weights.value(y * 40 + j);
      }
      os << std::endl;
    }
  }
  os << "Defense" << std::endl;
  for (int y = 0; y < 9; ++y)
  {
    os << "Y: " << y + 1 << std::endl;
    for (int i = PTYPE_MIN; i <= PTYPE_MAX; ++i)
    {
      const Ptype ptype = static_cast<Ptype>(i);
      if (!isPiece(ptype) || isPromoted(ptype))
	continue;
      os << ptype << " ";
      for (int j = Ptype_Table.getIndexMin(unpromote(ptype));
	   j < Ptype_Table.getIndexLimit(unpromote(ptype)); ++j)
      {
	os << " " << weights.value(y * 40 + j + 360);
      }
      os << std::endl;
    }
  }
}

#if 0
// seems not to work at least in r1645
osl::misc::CArray<int, 2> gpsshogi::
PieceStandY::evalWithUpdateBoth(const NumEffectState &state,
				Move moved,
				const CArray<int, 2> &last_value) const
{
  return evalBoth(state);

  if (moved.ptype() == KING)
    return evalBoth(state);


  CArray<int, 2> result = last_value;
  if (moved.isDrop())
  {
    const Ptype ptype = moved.ptype();
    const int count = state.countPiecesOnStand(moved.player(), ptype);
    const int attack_index = index(ptype, moved.player(),
				   state.getKingPosition(alt(moved.player())),
				   count, true);
    const int defense_index = index(ptype, moved.player(),
				    state.getKingPosition(moved.player()),
				    count, false);
    if (moved.player() == BLACK)
    {
      result[0] -= (openingValue(attack_index) + openingValue(defense_index));
      result[1] -= (endgameValue(attack_index) + endgameValue(defense_index));
    }
    else
    {
      result[0] += (openingValue(attack_index) + openingValue(defense_index));
      result[1] += (endgameValue(attack_index) + endgameValue(defense_index));
    }
  }

  Ptype captured = moved.capturePtype();
  if (captured != PTYPE_EMPTY)
  {
    const Ptype ptype = unpromote(captured);
    const int count = state.countPiecesOnStand(moved.player(), ptype) - 1;
    const int attack_index = index(ptype, moved.player(),
				   state.getKingPosition(alt(moved.player())),
				   count, true);
    const int defense_index = index(ptype, moved.player(),
				    state.getKingPosition(moved.player()),
				    count, false);
    if (moved.player() == BLACK)
    {
      result[0] += (openingValue(attack_index) + openingValue(defense_index));
      result[1] += (endgameValue(attack_index) + endgameValue(defense_index));
    }
    else
    {
      result[0] -= (openingValue(attack_index) + openingValue(defense_index));
      result[1] -= (endgameValue(attack_index) + endgameValue(defense_index));
    }
  }

  return result;
}
#endif

void gpsshogi::PieceStandCombinationBoth::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  int black_index = 0;
  int white_index = 0;
  black_index |= ((state.hasPieceOnStand<ROOK>(BLACK) ? 1 : 0) << 6);
  black_index |= ((state.hasPieceOnStand<BISHOP>(BLACK) ? 1 : 0) << 5);
  black_index |= ((state.hasPieceOnStand<GOLD>(BLACK) ? 1 : 0) << 4);
  black_index |= ((state.hasPieceOnStand<SILVER>(BLACK) ? 1 : 0) << 3);
  black_index |= ((state.hasPieceOnStand<KNIGHT>(BLACK) ? 1 : 0) << 2);
  black_index |= ((state.hasPieceOnStand<LANCE>(BLACK) ? 1 : 0) << 1);
  black_index |= ((state.hasPieceOnStand<PAWN>(BLACK) ? 1 : 0) << 0);
  white_index |= ((state.hasPieceOnStand<ROOK>(WHITE) ? 1 : 0) << 6);
  white_index |= ((state.hasPieceOnStand<BISHOP>(WHITE) ? 1 : 0) << 5);
  white_index |= ((state.hasPieceOnStand<GOLD>(WHITE) ? 1 : 0) << 4);
  white_index |= ((state.hasPieceOnStand<SILVER>(WHITE) ? 1 : 0) << 3);
  white_index |= ((state.hasPieceOnStand<KNIGHT>(WHITE) ? 1 : 0) << 2);
  white_index |= ((state.hasPieceOnStand<LANCE>(WHITE) ? 1 : 0) << 1);
  white_index |= ((state.hasPieceOnStand<PAWN>(WHITE) ? 1 : 0) << 0);
  if (black_index > white_index)
  {
    features.add((black_index << 7) | white_index, 1);
  }
  else if (black_index < white_index)
  {
    features.add((white_index << 7) | black_index, -1);
  }
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
