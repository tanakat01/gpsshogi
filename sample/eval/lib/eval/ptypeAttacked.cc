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
  : EvalComponent(DIM)
{
}

gpsshogi::
PtypeAttackedLong::~PtypeAttackedLong()
{
}

int gpsshogi::
PtypeAttackedLong::index(Piece p, const NumEffectState& state)
{
  const Position target = p.position();
  if (state.hasEffectLong<LANCE>(alt(p.owner()), target))
    return index(p.ptype(), LANCE, state.hasEffectBy(p.owner(), p.position()));
  if (state.hasEffectLong<BISHOP>(alt(p.owner()), target))
    return index(p.ptype(), BISHOP, state.hasEffectBy(p.owner(), p.position()));
  if (state.hasEffectLong<ROOK>(alt(p.owner()), target))
    return index(p.ptype(), ROOK, state.hasEffectBy(p.owner(), p.position()));
  return -1;
}

int gpsshogi::
PtypeAttackedLong::pieceValue(const NumEffectState& state, Piece p) const
{
  if (p.position().isPieceStand())
    return 0;
  const int index = this->index(p, state);
  if (index < 0)
    return 0;
  return eval::delta(p.owner())*values[index];
}

int gpsshogi::
PtypeAttackedLong::eval(const NumEffectState& state) const
{
  int result = 0;
#if 0
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand())
      continue;
    const int index = this->index(p, state);
    if (index < 0)
      continue;
    if (p.owner() == BLACK) {
      result += values[index];
    } else {
      result -= values[index];
    }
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
	result += values[index(attacked.ptype(), LANCE, state.hasEffectBy(attacked.owner(), attacked.position()))]*osl::eval::delta(attacked.owner());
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
	  result += values[index(attacked.ptype(), BISHOP, state.hasEffectBy(attacked.owner(), attacked.position()))]*osl::eval::delta(attacked.owner());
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
	  result += values[index(attacked.ptype(), ROOK, state.hasEffectBy(attacked.owner(), attacked.position()))]*eval::delta(attacked.owner());
	  break;
	}
      }
    }
  }
#endif
  return result;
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

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
