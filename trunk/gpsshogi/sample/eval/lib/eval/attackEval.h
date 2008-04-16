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
    enum { min_x = 0, max_x = 5, min_y = -3, max_y = 3 };
    enum { 
      range_x = max_x - min_x + 1,
      range_y = max_y - min_y + 1,
      DIM = range_x*range_y*PTYPE_SIZE 
    };
    AttackEval();
    ~AttackEval();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    int pieceValue(const NumEffectState& state, Piece p) const;
    /** 通常用 */
    static int index(Piece king, Piece attack);
    /** 通常用 */
    static int index(Piece king, Position, Ptype);
    /** rotate済 */
    static int index(Position, Position, Ptype);
    int sum(int index) const 
    {
      return values[index];
    }
    int weight(Player attack, int index) const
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
