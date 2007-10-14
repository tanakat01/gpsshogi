/* ptypeAttacked.cc
 */
#include "eval/ptypeAttacked.h"
#include "osl/effect_util/effectUtil.h"
#include <iostream>
#include <iomanip>

gpsshogi::
PtypeAttacked::PtypeAttacked()
  : HasWeights<EvalBase>(DIM)
{
}

gpsshogi::
PtypeAttacked::~PtypeAttacked()
{
}

int gpsshogi::
PtypeAttacked::index(Piece p, const NumEffectState& state)
{
  const Ptype attack = EffectUtil::cheapestPiece(alt(p.owner()), state, p.position()).ptype();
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
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
