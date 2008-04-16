/* ptypeAttacked.h
 */
#ifndef _PTYPEATTACKED_H
#define _PTYPEATTACKED_H

#include "eval/eval.h"
namespace gpsshogi
{
  using namespace osl;

  class PtypeAttacked : public EvalComponent
  {
  public:
    enum { DIM = (PTYPE_MAX+1-PTYPE_PIECE_MIN)*(PTYPE_MAX+1-PTYPE_MIN) };
    PtypeAttacked();
    ~PtypeAttacked();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static int index(Piece, const NumEffectState& state);
    static int index(Ptype self, Ptype attack)
    {
      return (self-PTYPE_PIECE_MIN)*(PTYPE_MAX+1-PTYPE_MIN)+attack;
    }
  };
  class PtypeAttackedLong : public EvalComponent
  {
  public:
    enum { DIM = (PTYPE_MAX+1-PTYPE_PIECE_MIN)*6 };
    PtypeAttackedLong();
    ~PtypeAttackedLong();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    int pieceValue(const NumEffectState& state, Piece p) const;
    static int index(Piece, const NumEffectState& state);
    static int index(Ptype self, Ptype attack, bool has_support)
    {
      assert(attack == LANCE || attack == BISHOP || attack == ROOK);
      const int attack_base = (attack == LANCE) ? 0 : attack - BISHOP + 1;
      return (self-PTYPE_PIECE_MIN)*6+attack_base*2+has_support;
    }
  };

}
#endif /* _PTYPEATTACKED_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


