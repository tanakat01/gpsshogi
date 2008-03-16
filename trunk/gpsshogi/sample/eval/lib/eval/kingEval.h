/* kingEval.h
 */
#ifndef _KINGEVAL_H
#define _KINGEVAL_H

#include "eval/eval.h"
#include "osl/eval/evalTraits.h"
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

  class PtypePosition : public EvalComponent
  {
    enum { DIM = (9+5)*PTYPE_SIZE };
  public:
    PtypePosition();
    ~PtypePosition();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static std::pair<int,int> index(Piece);
    static std::pair<int,int> index(Player, Position, Ptype);
    static std::pair<int,int> index(Position, Ptype);
    int sum(const std::pair<int,int>& index) const 
    {
      return values[index.first] + values[index.second];
    }
    int weight(Player owner, const std::pair<int,int>& index) const 
    {
      return osl::eval::delta(owner) * sum(index);      
    }
    void showAll(std::ostream& os) const;
  }; 
}

#endif /* _KINGEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
