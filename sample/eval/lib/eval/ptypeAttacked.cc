/* ptypeAttacked.cc
 */
#include "eval/ptypeAttacked.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/eval/evalTraits.h"
#include <iostream>
#include <iomanip>

gpsshogi::
PtypeAttacked::PtypeAttacked()
  : EvalComponent(DIM)
{
}

gpsshogi::
PtypeAttacked::~PtypeAttacked()
{
}

int gpsshogi::
PtypeAttacked::index(Piece p, const NumEffectState& state)
{
  const Ptype attack = EffectUtil::cheapestPtype(alt(p.owner()), state, p.position());
  return index(p.ptype(), attack);
}

int gpsshogi::
PtypeAttacked::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    if (p.owner() == BLACK) {
      result += values[index(p, state)];
    } else {
      result -= values[index(p, state)];
    }
  }
  return result;
}

void gpsshogi::
PtypeAttacked::features(const NumEffectState& state, double& value,
			vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  CArray<int, DIM> indices = {{ 0 }};
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    int index = this->index(p, state);
    indices[index] += (p.owner() == BLACK) ? 1 : -1;
  }
  for (int i=0; i<DIM; ++i) {
    if (indices[i] == 0)
      continue;
    v.push_back(std::make_pair(i+offset, indices[i]));
    value += values[i]*indices[i];
  }
}

void gpsshogi::
PtypeAttacked::showSummary(std::ostream& os) const
{
  os << "PtypeAttacked " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int s=PTYPE_PIECE_MIN; s<PTYPE_SIZE; ++s) {
    Ptype self = static_cast<Ptype>(s);
    os << std::setw(8) << self << " ";
    for (int a=PTYPE_MIN; a<PTYPE_SIZE; ++a) {
      Ptype attack = static_cast<Ptype>(a);
      os << "  " << Ptype_Table.getCsaName(attack) << " " << values[index(self, attack)];
    }
    os << "\n";
  }
}

/* ------------------------------------------------------------------------- */

gpsshogi::
PtypeAttackedLong::PtypeAttackedLong()
{
}

gpsshogi::
PtypeAttackedLong::~PtypeAttackedLong()
{
}

void gpsshogi::
PtypeAttackedLong::features(const NumEffectState& state, double& value,
			vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  CArray<int, DIM> indices = {{ 0 }};
#if 0
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    const int index = this->index(p, state);
    if (index < 0)
      continue;
    std::cerr << "i " << p << "\n";
    indices[index] += (p.owner() == BLACK) ? 1 : -1;
  }
#else
  for (int i=PtypeTraits<LANCE>::indexMin; i<PtypeTraits<LANCE>::indexLimit; ++i) {
    const Piece lance = state.getPieceOf(i);
    if (lance.ptype() != LANCE || lance.position().isPieceStand())
      continue;
    Position pos=Board_Table.nextPosition(lance.owner(), lance.position(), U);
    while (state.getPieceAt(pos).isEmpty()) {
      pos = Board_Table.nextPosition(lance.owner(), pos, U);
      const Piece attacked = state.getPieceAt(pos);
      if (attacked.isOnBoardByOwner(alt(lance.owner()))) {
	indices[index(attacked.ptype(), LANCE, state.hasEffectBy(attacked.owner(), attacked.position()))] += osl::eval::delta(attacked.owner());
	break;
      }
    }
  }
  CArray<Direction,4> diag = {{ UL, UR, DL, DR }};
  for (int d=0; d<4; ++d) {
    const Direction dir = diag[d];
    for (int i=PtypeTraits<BISHOP>::indexMin; i<PtypeTraits<BISHOP>::indexLimit; ++i) {
      const Piece bishop = state.getPieceOf(i);
      if (bishop.position().isPieceStand())
	continue;
      Position pos=Board_Table.nextPosition(bishop.owner(), bishop.position(), dir);
      while (state.getPieceAt(pos).isEmpty()) {
	pos = Board_Table.nextPosition(bishop.owner(), pos, dir);
	const Piece attacked = state.getPieceAt(pos);
	if (attacked.isOnBoardByOwner(alt(bishop.owner()))) {
	  indices[index(attacked.ptype(), BISHOP, state.hasEffectBy(attacked.owner(), attacked.position()))] += osl::eval::delta(attacked.owner());
	  break;
	}
      }
    }
  }
  CArray<Direction,4> vert_horiz = {{ U, D, L, R }};
  for (int d=0; d<4; ++d) {
    const Direction dir = vert_horiz[d];
    for (int i=PtypeTraits<ROOK>::indexMin; i<PtypeTraits<ROOK>::indexLimit; ++i) {
      const Piece rook = state.getPieceOf(i);
      if (rook.position().isPieceStand())
	continue;
      Position pos=Board_Table.nextPosition(rook.owner(), rook.position(), dir);
      while (state.getPieceAt(pos).isEmpty()) {
	pos = Board_Table.nextPosition(rook.owner(), pos, dir);
	const Piece attacked = state.getPieceAt(pos);
	if (attacked.isOnBoardByOwner(alt(rook.owner()))) {
	  indices[index(attacked.ptype(), ROOK, state.hasEffectBy(attacked.owner(), attacked.position()))] += eval::delta(attacked.owner());
	  break;
	}
      }
    }
  }
#endif
  for (int i=0; i<DIM; ++i) {
    if (indices[i] == 0)
      continue;
    v.push_back(std::make_pair(i+offset, indices[i]));
    value += values[i]*indices[i];
  }
}

void gpsshogi::
PtypeAttackedLong::showSummary(std::ostream& os) const
{
  CArray<Ptype, 3> attacks = {{ LANCE, BISHOP, ROOK }};
  os << "PtypeAttackedLong " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int s=PTYPE_PIECE_MIN; s<PTYPE_SIZE; ++s) {
    const Ptype self = static_cast<Ptype>(s);
    os << std::setw(8) << self << " ";
    for (size_t a=0; a<attacks.size(); ++a) {
      const Ptype attack = attacks[a];
      os << "  " << Ptype_Table.getCsaName(attack) << " " << values[index(self, attack, false)] << " " << values[index(self, attack, true)];
    }
    os << "\n";
  }
}

int gpsshogi::
MajorGoldSilverAttacked::index(const NumEffectState &state, Piece piece) const
{
  return piece.ptype() + (state.getTurn() == piece.owner() ? 0 : PTYPE_SIZE);
}

template <osl::Ptype PTYPE>
int gpsshogi::
MajorGoldSilverAttacked::evalOne(const NumEffectState &state) const
{
  int result = 0;
  for (int i = PtypeTraits<PTYPE>::indexMin;
       i < PtypeTraits<PTYPE>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() &&
	state.hasEffectBy(alt(piece.owner()), piece.position()))
    {
      const int weight = value(index(state, piece));
      if (piece.owner() == BLACK)
	result += weight;
      else
	result -= weight;
    }
  }
  return result;
}

int gpsshogi::MajorGoldSilverAttacked::eval(const NumEffectState &state) const
{
  int result = 0;
  result += evalOne<ROOK>(state);
  result += evalOne<BISHOP>(state);
  result += evalOne<GOLD>(state);
  result += evalOne<SILVER>(state);

  return result;
}

template <osl::Ptype PTYPE>
void gpsshogi::
MajorGoldSilverAttacked::featureOne(const NumEffectState &state,
				    CArray<int, PTYPE_SIZE * 2> &features) const
{
  for (int i = PtypeTraits<PTYPE>::indexMin;
       i < PtypeTraits<PTYPE>::indexLimit;
       ++i)
  {
    const Piece piece = state.getPieceOf(i);
    if (piece.isOnBoard() &&
	state.hasEffectBy(alt(piece.owner()), piece.position()))
    {
      if (piece.owner() == BLACK)
	features[index(state, piece)] += 1;
      else
	features[index(state, piece)] -= 1;
    }
  }
}
void gpsshogi::MajorGoldSilverAttacked::features(
  const NumEffectState &state, double &value,
  vector<std::pair<int, double> > &diffs, int offset) const
{
  CArray<int, PTYPE_SIZE * 2> feature_count;
  feature_count.fill(0);
  value = 0.0;
  featureOne<ROOK>(state, feature_count);
  featureOne<BISHOP>(state, feature_count);
  featureOne<GOLD>(state, feature_count);
  featureOne<SILVER>(state, feature_count);
  for (size_t i = 0; i < feature_count.size(); ++i)
  {
    if (feature_count[i] != 0)
    {
      diffs.push_back(std::make_pair(offset + i, feature_count[i]));
      value += this->value(i) * feature_count[i];
    }
  }
}

void gpsshogi::MajorGoldSilverAttacked::showSummary(std::ostream &os) const
{
  os << name() << std::endl;
  for (int i = 0; i < PTYPE_SIZE; ++i)
  {
    const Ptype ptype = static_cast<Ptype>(i);
    const Ptype basic = unpromote(ptype);
    if (isMajorBasic(basic) || basic == GOLD || basic == SILVER)
    {
      os << ptype << " " << value(i)
	 << " " << value(i + PTYPE_SIZE) << std::endl;
    }
  }
}

void gpsshogi::
NonPawnAttacked::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  PieceMask black_attacked = state.effectedMask(WHITE) & state.getOnBoardMask(BLACK);
  black_attacked.reset(state.getKingPiece<BLACK>().number());
  mask_t black_ppawn = state.promotedPieces().getMask<PAWN>() & black_attacked.selectBit<PAWN>();
  black_attacked.clearBit<PAWN>();
  while (black_attacked.any())
  {
    const Piece piece = state.getPieceOf(black_attacked.takeOneBit());
    features.add(index(state, piece), 1);
  }
  while (black_ppawn.any())
  {
    const Piece piece = state.getPieceOf(black_ppawn.takeOneBit());
    features.add(index(state, piece), 1);
  }
  PieceMask white_attacked = state.effectedMask(BLACK) & state.getOnBoardMask(WHITE);
  white_attacked.reset(state.getKingPiece<WHITE>().number());
  mask_t white_ppawn = state.promotedPieces().getMask<PAWN>() & white_attacked.selectBit<PAWN>();
  white_attacked.clearBit<PAWN>();
  while (white_attacked.any())
  {
    const Piece piece = state.getPieceOf(white_attacked.takeOneBit());
    features.add(index(state, piece), -1);
  }
  while (white_ppawn.any())
  {
    const Piece piece = state.getPieceOf(white_ppawn.takeOneBit());
    features.add(index(state, piece), -1);
  }
}

void gpsshogi::
NonPawnAttackedKingRelatve::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  PieceMask black_attacked = state.effectedMask(WHITE) & state.getOnBoardMask(BLACK);
  black_attacked.reset(state.getKingPiece<BLACK>().number());
  black_attacked.clearBit<PAWN>();
  while (black_attacked.any())
  {
    const Piece piece = state.getPieceOf(black_attacked.takeOneBit());
    features.add(index(state, piece, true), 1);
    features.add(index(state, piece, false), 1);
  }
  PieceMask white_attacked = state.effectedMask(BLACK) & state.getOnBoardMask(WHITE);
  white_attacked.reset(state.getKingPiece<WHITE>().number());
  white_attacked.clearBit<PAWN>();
  while (white_attacked.any())
  {
    const Piece piece = state.getPieceOf(white_attacked.takeOneBit());
    features.add(index(state, piece, true), -1);
    features.add(index(state, piece, false), -1);
  }
}

void gpsshogi::
NonPawnAttackedPtype::featuresOneNonUniq(
  const NumEffectState &state,
  IndexCacheI<MaxActiveWithDuplication> &features) const
{
  PieceMask black_attacked = state.effectedMask(WHITE) & state.getOnBoardMask(BLACK);
  black_attacked.reset(state.getKingPiece<BLACK>().number());
  mask_t black_ppawn = state.promotedPieces().getMask<PAWN>() & black_attacked.selectBit<PAWN>();
  black_attacked.clearBit<PAWN>();
  black_attacked.orMask(PtypeFuns<PAWN>::indexNum, black_ppawn);
  while (black_attacked.any())
  {
    const Piece piece = state.getPieceOf(black_attacked.takeOneBit());
    PieceMask attacking =
      state.getEffect(piece.position()) & state.getOnBoardMask(WHITE);
    while (attacking.any())
    {
      const Piece attack = state.getPieceOf(attacking.takeOneBit());
      assert(attack.owner() == WHITE);
      features.add(index(state, piece, attack.ptype()), 1);
    }
  }
  PieceMask white_attacked = state.effectedMask(BLACK) & state.getOnBoardMask(WHITE);
  white_attacked.reset(state.getKingPiece<WHITE>().number());
  mask_t white_ppawn = state.promotedPieces().getMask<PAWN>() & white_attacked.selectBit<PAWN>();
  white_attacked.clearBit<PAWN>();
  white_attacked.orMask(PtypeFuns<PAWN>::indexNum, white_ppawn);
  while (white_attacked.any())
  {
    const Piece piece = state.getPieceOf(white_attacked.takeOneBit());
    PieceMask attacking =
      state.getEffect(piece.position()) & state.getOnBoardMask(BLACK);
    while (attacking.any())
    {
      const Piece attack = state.getPieceOf(attacking.takeOneBit());
      assert(attack.owner() == BLACK);
      features.add(index(state, piece, attack.ptype()), -1);
    }
  }
}
/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
