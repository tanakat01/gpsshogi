/* progressRichEval.h
 */
#ifndef _PROGRESSRICHEVAL_H
#define _PROGRESSRICHEVAL_H

#include "eval/eval.h"
namespace gpsshogi
{
#if 0
  class ProgressRichEval : public Eval
  {
    PieceEval piece;
    boost::ptr_vector<EvalComponent> others;
    size_t dim;
  public:
    ProgressRichEval();
    ~ProgressRichEval();
    int eval(const NumEffectState&) const;
    int newValue(const NumEffectState& new_state, Move moved, int old_value) const;

    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    void saveWeight(double*) const;

    int value(size_t index) const {
      if (index == 0)
	return 1;
      --index;
      for (size_t i=0; i<others.size(); ++i) {
	if (index < others[i].dimension())
	  return others[i].value(index);
	index -= others[i].dimension();
      }
      assert(0);
      return 0;
    }
    void add(int index, int delta) {
      if (index == 0)
	return;
      --index;
      for (size_t i=0; i<others.size(); ++i) {
	if (index < (int)others[i].dimension())
	  return others[i].add(index, delta);
	index -= others[i].dimension();
      }
      assert(0);
    }
    
    size_t dimension() const {
      return dim;
    }
    size_t lambdaStart() const { return 1; };
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    void setRandom();

    class Stack;
    friend class Stack;
    EvalValueStack *newStack(const NumEffectState& state);
  };
#endif
}


#endif /* _PROGRESSRICHEVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
