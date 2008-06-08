/* kingEval.h
 */
#ifndef _KINGEVAL_H
#define _KINGEVAL_H

#include "eval/eval.h"
#include "eval/pieceFeature.h"
#include "osl/eval/experimental/ptypePosition.h"
#include "osl/eval/experimental/kingArea.h"
namespace gpsshogi
{
  using namespace osl;

  class KingEval : public HasWeights<EvalBase>
  {
  public:
    KingEval();
    ~KingEval();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static int index(Piece);
    static int index(Position);
    const std::string name() const { return "KingEval"; };
  }; 

  typedef osl::eval::experimental::PtypePosition PtypePositionFeature;
  class PtypePosition : public PieceFeatureIncremental<PtypePositionFeature>
  {
  public:
    PtypePosition();
    ~PtypePosition();
    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream& os) const;
    const std::string name() const { return "PtypePosition"; };
  }; 

  typedef osl::eval::experimental::KingArea KingAreaFeature;
  class KingArea : public PieceFeatureIncremental<KingAreaFeature>
  {
  public:
    KingArea();
    ~KingArea();
    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream& os) const;
    const std::string name() const { return "KingArea"; };
  }; 
}

#endif /* _KINGEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
