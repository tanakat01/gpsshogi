/* kingEval.h
 */
#ifndef _KINGEVAL_H
#define _KINGEVAL_H

#include "eval/eval.h"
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
  }; 

  class PtypePosition : public HasWeights<EvalBase>
  {
    enum { DIM = (9+5)*PTYPE_SIZE };
  public:
    PtypePosition();
    ~PtypePosition();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static std::pair<int,int> index(Piece);
    static std::pair<int,int> index(Position, Ptype);
    double sum(const std::pair<int,int>& index) const 
    {
      return values[index.first] + values[index.second];
    }
    void showAll(std::ostream& os) const;
  }; 
}

#endif /* _KINGEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
