/* ptypeAttacked.h
 */
#ifndef _PTYPEATTACKED_H
#define _PTYPEATTACKED_H

#include "eval/pieceFeature.h"
#include "osl/eval/experimental/ptypeAttackedLong.h"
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
    const std::string name() const { return "PtypeAttacked"; };
  };

  typedef osl::eval::experimental::PtypeAttackedLong PtypeAttackedLongFeature;
  class PtypeAttackedLong : public PieceFeature<PtypeAttackedLongFeature>
  {
  public:
    PtypeAttackedLong();
    ~PtypeAttackedLong();

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    const std::string name() const { return "PtypeAttackedLong"; };
  };
}
#endif /* _PTYPEATTACKED_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


