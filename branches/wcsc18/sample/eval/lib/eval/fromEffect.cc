/* fromEffect.cc
 */
#include "eval/fromEffect.h"
#include "osl/effect_util/additionalEffect.h"
#include "osl/eval/pieceEval.h"
#include <iostream>
#include <iomanip>

void gpsshogi::
FromEffect::features(const NumEffectState& state, double& value,
		     vector<std::pair<int, double> >& v, int offset) const
{
  value = 0.0;
  CArray<double, DIM> indices = {{ 0 }};
  for (int i=0; i<Piece::SIZE; ++i) {
    Piece p = state.getPieceOf(i);
    if (! p.isOnBoard() || p.ptype() == KING)
      continue;
    int index = this->index(p, state);
    indices[index] += osl::eval::delta(p.owner())*1;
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
  for (int p=PTYPE_PIECE_MIN; p<=PTYPE_MAX; ++p) {
    os << "  " << (Ptype)p << " ";
    for (int a=0; a<3; ++a) {
      for (int d=0; d<3; ++d) {
	os << "  +" << a << "/-" << d << " " << values[(a*3+d)*PTYPE_SIZE+p];
      }
    }
    os << "\n";
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
