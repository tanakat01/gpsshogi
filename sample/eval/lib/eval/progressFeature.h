/* progressFeature.h
 */
#ifndef _PROGRESSFEATURE_H
#define _PROGRESSFEATURE_H

#include "eval/eval.h"
#include "osl/eval/experimental/testEval.h"
#include <algorithm>
namespace gpsshogi
{
  class ProgressFeatureBase : public Eval
  {
  protected:
    boost::ptr_vector<EvalComponent> all;
  private:
    int max_progress;
    size_t dim, max_active;
  public:
    ProgressFeatureBase();
    ~ProgressFeatureBase();

    virtual double meanAbsProgress() const=0;
  protected:
    /** call once in constructor of subclass, after all EvalComponents added */
    void addFinished();
  public:
    int eval(const NumEffectState&) const;
    int newValue(const NumEffectState& new_state, Move moved, int old_value) const;

    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    void saveWeight(double*) const;

    int flatValue(size_t index) const {
      for (size_t i=0; i<all.size(); ++i) {
	if (index < all[i].dimension())
	  return all[i].value(index);
	index -= all[i].dimension();
      }
      return max_progress;
    }
    void add(int index, int delta) {
      for (size_t i=0; i<all.size(); ++i) {
	if (index < (int)all[i].dimension())
	  return all[i].add(index, delta);
	index -= all[i].dimension();
      }
      max_progress = delta;
    }
    size_t dimension() const { return dim; }
    size_t lambdaStart() const { return osl::PTYPE_SIZE; };
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    void setRandom();

    size_t maxActive() const;
    int pawnValue() const;

    int maxProgress() const { return max_progress; }

    class Stack;
    friend class Stack;
    EvalValueStack *newStack(const NumEffectState& state);
#ifdef ADD_MIDEVAL
    static int compose(int progress, int progress_max, int independent, int opening, int midgame, int endgame)
    {
      const int c = progress_max/2;
      progress = std::max(std::min(progress, progress_max), 0);
      int sum = independent * progress_max;
      if (progress < c) 
      {
	sum += opening * 2*(c - progress);
	sum += midgame * 2*progress;
      }
      else 
      {
	sum += midgame * 2*(progress_max - progress);
	sum += endgame * 2*(progress - c);
      }
      return sum;
    }
#else
    static int compose(int progress, int progress_max, int independent, int opening, int endgame)
    {
      progress = std::max(std::min(progress, progress_max), 0);
      return independent*progress_max
	+ opening*(progress_max - progress) + endgame*progress;
    }
#endif
  };
  
  class NullProgressFeatureEval : public ProgressFeatureBase
  {
  public:
    NullProgressFeatureEval();
    ~NullProgressFeatureEval();
    double meanAbsProgress() const;
  };
  class HandProgressFeatureEval : public ProgressFeatureBase
  {
    struct HandProgress;
  public:
    HandProgressFeatureEval();
    ~HandProgressFeatureEval();
    double meanAbsProgress() const;
  };

  class EffectProgressFeatureEval : public ProgressFeatureBase
  {
  public:
    EffectProgressFeatureEval();
    ~EffectProgressFeatureEval() { }
    double meanAbsProgress() const;
  };
}

#endif /* _PROGRESSFEATURE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
