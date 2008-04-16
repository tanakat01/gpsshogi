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
    enum { min_x = 0, max_x = 5, min_y = -3, max_y = 3 };
    enum { 
      range_x = max_x - min_x + 1,
      range_y = max_y - min_y + 1,
      DIM = range_x*range_y*PTYPE_SIZE 
    };
    DefenseEval();
    ~DefenseEval();
    int eval(const NumEffectState&) const;
    int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;
    size_t maxActive() const;

    int pieceValue(const NumEffectState& state, Piece p) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    static int index(Piece, Piece);
    static int index(Piece, Position, Ptype);
    static int index(Position, Position, Ptype);
    int sum(int index) const 
    {
      return values[index];
    }
    int weight(Player defense, int index) const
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


