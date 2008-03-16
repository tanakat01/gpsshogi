/* attackEval.h
 */
#ifndef _ATTACKEVAL_H
#define _ATTACKEVAL_H

#include "eval/eval.h"
#include "osl/eval/evalTraits.h"
namespace gpsshogi
{
  using namespace osl;

  class AttackEval : public EvalComponent
  {
  public:
    enum { DIM = (17+9)*PTYPE_SIZE };
    AttackEval();
    ~AttackEval();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    /** 通常用 */
    static std::pair<int,int> index(Piece king, Piece attack);
    /** 通常用 */
    static std::pair<int,int> index(Piece king, Position, Ptype);
    /** rotate済 */
    static std::pair<int,int> index(Position, Position, Ptype);
    int sum(const std::pair<int,int>& index) const 
    {
      return values[index.first] + values[index.second];
    }
    int weight(Player attack, const std::pair<int,int>& index) const
    {
      return osl::eval::delta(attack) * sum(index);
    }
  };

}
#endif /* _ATTACKEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
