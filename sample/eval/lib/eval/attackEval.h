/* attackEval.h
 */
#ifndef _ATTACKEVAL_H
#define _ATTACKEVAL_H

#include "eval/eval.h"
namespace gpsshogi
{
  using namespace osl;

  class AttackEval : public HasWeights<EvalBase>
  {
  public:
    enum { DIM = (17+9)*PTYPE_SIZE };
    AttackEval();
    ~AttackEval();
    int eval(const NumEffectState&) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    static std::pair<int,int> index(Piece, Piece);
    static std::pair<int,int> index(Position, Position, Ptype);
    double sum(const std::pair<int,int>& index) const 
    {
      return values[index.first] + values[index.second];
    }
  };

}
#endif /* _ATTACKEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
