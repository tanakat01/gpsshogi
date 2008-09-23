/* piecePair.h
 */
#ifndef _PIECEPAIR_H
#define _PIECEPAIR_H

#include "eval/eval.h"
#include "eval/pieceFeature.h"
#include "osl/eval/experimental/piecePair.h"
namespace gpsshogi
{
  using namespace osl;

  typedef osl::eval::experimental::PiecePair PiecePairFeature;
  class PiecePair : public PieceFeatureIncremental<PiecePairFeature>
  {
  public:
    PiecePair();
    ~PiecePair();
    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream& os) const;
    void setRandom();
    void setWeightScale(const double*, const double& scale);
    const std::string name() const { return "PiecePair"; };
  };
}

#endif /* _PIECEPAIR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
