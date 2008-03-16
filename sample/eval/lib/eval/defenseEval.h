/* defenseEval.h
 */
#ifndef _DEFENSEEVAL_H
#define _DEFENSEEVAL_H

#include "eval/eval.h"
#include "osl/eval/evalTraits.h"
namespace gpsshogi
{
  using namespace osl;

  class DefenseEval : public EvalComponent
  {
  public:
    enum { DIM = (17+9)*PTYPE_SIZE };
    DefenseEval();
    ~DefenseEval();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    static std::pair<int,int> index(Piece, Piece);
    static std::pair<int,int> index(Piece, Position, Ptype);
    static std::pair<int,int> index(Position, Position, Ptype);
    int sum(const std::pair<int,int>& index) const 
    {
      return values[index.first] + values[index.second];
    }
    int weight(Player defense, const std::pair<int,int>& index) const
    {
      return osl::eval::delta(defense) * sum(index);
    }
  };

}
#endif /* _DEFENSEEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


