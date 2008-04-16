/* fromEffect.cc
 */
#include "eval/fromEffect.h"
#include "osl/effect_util/additionalEffect.h"
#include "osl/eval/pieceEval.h"
#include <iostream>
#include <iomanip>

gpsshogi::
FromEffect::FromEffect()
  : EvalComponent(DIM)
{
}

gpsshogi::
FromEffect::~FromEffect()
{
}

double gpsshogi::FromEffect::scale(PtypeO ptypeo) 
{
  return 2*osl::eval::Ptype_Eval_Table.value(ptypeo)/(double)osl::eval::Ptype_Eval_Table.value(PAWN);
}

std::pair<int,int> gpsshogi::
FromEffect::count(Player me, const NumEffectState& state, Position position) 
{
  int attack = 0, defense = 0;
  assert(position.isOnBoard());
  const Player attacker = alt(me);
  attack = std::min(2, state.countEffect(attacker, position));
  defense = std::min(2, state.countEffect(alt(attacker), position));
  return std::make_pair(attack, defense);
}

int gpsshogi::
FromEffect::pieceValue(const NumEffectState& state, Piece p) const
{
  if (p.position().isPieceStand() || p.ptype() == KING)
    return 0;
  double scale = this->scale(p.ptypeO());
  return  (int)(values[index(p, state)]*scale);
}

int gpsshogi::
FromEffect::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand() || p.ptype() == KING)
      continue;
    double scale = this->scale(p.ptypeO());
    result += (int)(values[index(p, state)]*scale);
  }
  return result;
}
int gpsshogi::
FromEffect::evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const
{
  if (Ptype_Table.hasLongMove(moved.ptype()))
    return eval(state);
  NumBitmapEffect effect = state.getEffect(moved.to());
  if ((moved.capturePtype() != PTYPE_EMPTY)
      || (effect.getMask(1) & mask_t::makeDirect(PtypeFuns<LANCE>::indexMask)).any()
      || (effect.getMask(1) & mask_t::makeDirect(PtypeFuns<ROOK>::indexMask)).any()
      || (effect.getMask(1) & mask_t::makeDirect(PtypeFuns<BISHOP>::indexMask)).any())
    return eval(state);
  const Player player = moved.player();
  int result = last_value;
  if (! moved.isDrop()) {
    NumBitmapEffect effect = state.getEffect(moved.from());
    if ((effect.getMask(1) & mask_t::makeDirect(PtypeFuns<LANCE>::indexMask)).any()
	|| (effect.getMask(1) & mask_t::makeDirect(PtypeFuns<ROOK>::indexMask)).any()
	|| (effect.getMask(1) & mask_t::makeDirect(PtypeFuns<BISHOP>::indexMask)).any())
      return eval(state);
    PieceMask ignore;
    ignore.set(state.getPieceAt(moved.to()).number());
    if (moved.ptype() != KING)
    {
      const int me = std::min(2, state.countEffect(player, moved.from(), ignore));
      const int op = std::min(2, state.countEffect(alt(player), moved.from()));
      double scale = this->scale(moved.oldPtypeO());
      result -= (int)(values[op*3+me]*scale);
    }
    unsigned int directions = Ptype_Table.getMoveMask(moved.oldPtype());
    while (directions) {
      const int d = osl::misc::BitOp::takeOneBit(directions);
      const Position to = Board_Table.nextPosition(player, moved.from(), Direction(d));
      if (to == moved.to()) 	// only valid for moves without capture
	continue;
      const Piece p = state.getPieceAt(to);
      if (! p.isPiece() || p.ptype() == KING)
	continue;

      const int me = state.countEffect(player, to, ignore);
      if (me >= 2)
	continue;
      const int op = std::min(2, state.countEffect(alt(player), to));
      double scale = this->scale(p.ptypeO());
      if (p.owner() == player) {
	result -= (int)(values[op*3+me+1]*scale);
	result += (int)(values[op*3+me]*scale);      
      }
      else {
	result -= (int)(values[(me+1)*3+op]*scale);
	result += (int)(values[me*3+op]*scale);      
      }
    }    
  }

  // to
  if (moved.ptype() != KING)
  {
    double scale = this->scale(moved.ptypeO());
    result += (int)(values[index(state.getPieceOnBoard(moved.to()), state)]*scale);
  }

  unsigned int directions = Ptype_Table.getMoveMask(moved.ptype());
  while (directions) {
    const int d = osl::misc::BitOp::takeOneBit(directions);
    const Position to = Board_Table.nextPosition(player, moved.to(), Direction(d));
    const Piece p = state.getPieceAt(to);
    if (! p.isPiece() || p.ptype() == KING)
      continue;
    const int me = state.countEffect(player, to);
    assert(me > 0);
    if (me > 2)
      continue;
    const int op = std::min(2, state.countEffect(alt(player), to));
    double scale = this->scale(p.ptypeO());
    if (p.owner() == player) {
      result -= (int)(values[op*3+me-1]*scale);
      result += (int)(values[op*3+me]*scale);      
    }
    else {
      result -= (int)(values[(me-1)*3+op]*scale);
      result += (int)(values[me*3+op]*scale);      
    }
  }
  return result;
}

void gpsshogi::
FromEffect::features(const NumEffectState& state, double& value,
		     vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  CArray<double, DIM> indices = {{ 0 }};
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand() || p.ptype() == KING)
      continue;
    int index = this->index(p, state);
    double scale = this->scale(p.ptypeO());
    indices[index] += scale;
  }
  for (int i=0; i<DIM; ++i) {
    if (indices[i] == 0)
      continue;
    v.push_back(std::make_pair(i+offset, indices[i]));
    value += (int)(values[i]*indices[i]);
  }
}

void gpsshogi::
FromEffect::showSummary(std::ostream& os) const
{
  os << "FromEffect " << values.min() << " " << values.sum()/(double)dimension() << " " << values.max() << "\n";
  for (int a=0; a<3; ++a) {
    for (int d=0; d<3; ++d) {
      os << "  +" << a << "/-" << d << " " << values[a*3+d];
    }
  }
  os << "\n";
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
