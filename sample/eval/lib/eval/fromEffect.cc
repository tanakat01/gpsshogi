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

std::pair<int,int> gpsshogi::
FromEffect::count(Player me, const NumEffectState& state, Position position) 
{
  int attack = 0, defense = 0;
  assert(position.isOnBoard());
  const Player attacker = alt(me);
  attack = std::min(2, state.countEffect(attacker, position));
  defense = std::min(2, state.countEffect(alt(attacker), position));
  if (attack && (attack < 2))
    attack = std::min(2, attack+AdditionalEffect::count2(state, position, attacker));
  if (defense && (defense < 2))
    defense = std::min(2, defense+AdditionalEffect::count2(state, position, alt(attacker)));
  return std::make_pair(attack, defense);
}

int gpsshogi::
FromEffect::eval(const NumEffectState& state) const
{
  int result = 0;
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (p.position().isPieceStand() || p.ptype() == KING)
      continue;
    double scale = 2*osl::eval::Ptype_Eval_Table.value(p.ptypeO())/(double)osl::eval::Ptype_Eval_Table.value(PAWN);
    result += (int)(values[index(p, state)]*scale);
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
    double scale = 2*osl::eval::Ptype_Eval_Table.value(p.ptypeO())/(double)osl::eval::Ptype_Eval_Table.value(PAWN);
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
