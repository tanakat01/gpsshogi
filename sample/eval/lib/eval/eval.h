/* eval.h
 */
#ifndef GPSSHOGI_LEARN_EVAL_H
#define GPSSHOGI_LEARN_EVAL_H

#include "eval/indexCache.h"
#include "osl/state/numEffectState.h"
#include "osl/eval/experimental/weights.h"
#include "osl/misc/random.h"
#include "osl/stl/vector.h"
#include <boost/scoped_array.hpp>
#include <boost/ptr_container/ptr_vector.hpp>
#include <utility>
#include <iosfwd>

namespace gpsshogi
{
  using namespace osl;

  class EvalValueStack
  {
  public:
    virtual ~EvalValueStack();
    virtual void push(const NumEffectState& new_state, Move moved)=0;
    virtual void pop()=0;
    virtual int value() const=0;
  };

  class EvalBase
  {
  public:
    virtual ~EvalBase();
    virtual int eval(const NumEffectState&) const=0;

    virtual int value(size_t index) const=0;
    virtual void add(int index, int delta)=0;
    virtual void setWeight(const double*)=0;
    virtual void saveWeight(double*) const=0;

    virtual size_t dimension() const=0;
    virtual size_t maxActive() const;
    virtual void features(const NumEffectState&, double& value,
			  vector<std::pair<int, double> >&, int offset) const=0;
    void features(const NumEffectState& state, double& value,
		  vector<std::pair<int, double> >& out) const
    {
      features(state, value, out, 0);
    }

    virtual void showSummary(std::ostream&) const;
    virtual void showAll(std::ostream&) const;
    virtual void setRandom()=0;

    virtual int pieceValue(const NumEffectState& state, Piece p) const;
    virtual bool hasPieceValue() const;
    virtual void showEvalSummary(const NumEffectState&) const;
    
    virtual int pawnValue() const;
  };

  class Eval : public EvalBase
  {
  public:
    virtual bool load(const char *filename)=0;
    virtual void save(const char *filename) const=0;
    virtual size_t lambdaStart() const=0;

    virtual EvalValueStack *newStack(const NumEffectState& state)=0;
  };

  typedef osl::eval::experimental::Weights Weights;

  template <class EvalOrEvalBase>
  class HasWeights : public EvalOrEvalBase, public Weights
  {
  public:
    explicit HasWeights(size_t dim=0);
    ~HasWeights();
    
    virtual int value(size_t index) const { return Weights::value(index); }
    virtual size_t dimension() const { return Weights::dimension(); }

    virtual void add(int index, int delta) { values[index] += delta; }
    virtual void setWeightScale(const double*, const double& scale);
    virtual void setWeight(const double *w) { setWeightScale(w, 1.0); }
    virtual void saveWeight(double*) const;
    virtual void setRandom() { Weights::setRandom(); }
  };

  class PieceEval : public HasWeights<Eval>
  {
  public:
    PieceEval();
    ~PieceEval();
    int eval(const NumEffectState&) const;
    int newValue(const NumEffectState& new_state, Move moved, int old_value) const;
    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);

    int value(size_t index) const { return HasWeights<Eval>::value(index); }
    int value(PtypeO ptypeo) const { 
      const int v = value(getPtype(ptypeo));
      return getOwner(ptypeo) == BLACK ? v : -v;
    }

    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    double differential(const NumEffectState& state, size_t index) const;
    void showSummary(std::ostream&) const;
    size_t lambdaStart() const { return dimension(); };

    int diff(Move) const;
    EvalValueStack *newStack(const NumEffectState& state);
    class Stack;
    friend class Stack;
  };

  class EvalComponent : public HasWeights<EvalBase> 
  {
  public:
    explicit EvalComponent(size_t dim=0) : HasWeights<EvalBase>(dim)
    {
    }
    /** 可能なら差分計算 */
    virtual int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const;
    virtual const std::string name() const=0;
  };

  class EvalComponentBoth : public HasWeights<EvalBase>
  {
  public:
    enum { MaxActiveWithDuplication = 2048 };// XXX: MaxActive + alpha
    explicit EvalComponentBoth(size_t dim=0) : HasWeights<EvalBase>(dim * 2),
					       one_dim(dim)
    {
    }
    virtual CArray<int, 2> evalBoth(const NumEffectState &state) const
    {
      CArray<int, 2> result;
      result.fill(0);
      IndexCacheI<MaxActiveWithDuplication> values; 
      featuresOneNonUniq(state, values);
      for (size_t i = 0; i < values.size(); ++i)
      {
	result[0] += values[i].second * openingValue(values[i].first);
	result[1] += values[i].second * endgameValue(values[i].first);
      }
      return result;
    }
    virtual CArray<int, 2> evalWithUpdateBoth(
      const NumEffectState& state,
      Move /*moved */,
      const CArray<int, 2> &/*last_values*/) const
    {
      return evalBoth(state);
    }
    virtual void features(const NumEffectState &state,
			  CArray<double, 2>& value,
			  vector<std::pair<int, double> >&diffs,
			  int offset,
			  int progress, int progress_max) const
    {
      value.fill(0);
      vector<std::pair<int, int> > values;
      featuresOne(state, values);
      for (size_t i = 0; i < values.size(); ++i)
      {
	diffs.push_back(std::make_pair(values[i].first + offset,
				       values[i].second * (progress_max - progress)));
	diffs.push_back(std::make_pair(values[i].first + offset + one_dim,
				       values[i].second * progress));
	value[0] += values[i].second * openingValue(values[i].first);
	value[1] += values[i].second * endgameValue(values[i].first);
      }
    }
    virtual const std::string name() const=0;
  protected:
    void featuresOne(const NumEffectState &,
		     vector<std::pair<int, int> >&) const;
    virtual void featuresOneNonUniq(const NumEffectState &,
				    IndexCacheI<MaxActiveWithDuplication>&) const=0;
    int openingValue(int index) const { return value(index); }
    int endgameValue(int index) const { return value(index + one_dim); }
    int one_dim;
  private:
    virtual int eval(const NumEffectState &state) const { return 0;}
    virtual int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const { return 0; }
    virtual void features(const NumEffectState&, double& value,
			  vector<std::pair<int, double> >&, int) const { }
  };

  class RichEval : public Eval
  {
    PieceEval piece;
    boost::ptr_vector<EvalComponent> others;
    bool fix_piece;
    size_t dim, max_active;
  public:
    RichEval(int richness, bool fix_piece=false);
    ~RichEval();
    int eval(const NumEffectState&) const;
    int newValue(const NumEffectState& new_state, Move moved, int old_value) const;

    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    void saveWeight(double*) const;

    int value(size_t index) const {
      if (fix_piece) {
	if (index == 0)
	  return 1;
	--index;
      } else {
	size_t pdim = piece.dimension();
	if (index < pdim)
	  return piece.value(index);
	index -= pdim;
      }
      for (size_t i=0; i<others.size(); ++i) {
	if (index < others[i].dimension())
	  return others[i].value(index);
	index -= others[i].dimension();
      }
      assert(0);
      return 0;
    }
    void add(int index, int delta) {
      if (fix_piece) {
	if (index == 0)
	  return;
	--index;
      } else {
	int pdim = piece.dimension();
	if (index < pdim)
	  piece.add(index, delta);
	index -= pdim;
      }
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
    size_t lambdaStart() const { return fix_piece ? 1 : piece.dimension(); };
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    void setRandom();

    size_t maxActive() const;

    int pieceValue(const NumEffectState& state, Piece p) const;
    bool hasPieceValue() const;
    void showEvalSummary(const NumEffectState&) const;

    class Stack;
    friend class Stack;
    EvalValueStack *newStack(const NumEffectState& state);
  };

  /**
   * osl::eval::ProgressEval に feature を追加
   */
  class ProgressEval : public HasWeights<Eval>
  {
  public:
    ProgressEval();
    ~ProgressEval();
    int eval(const NumEffectState&) const;
    int evalOther(const NumEffectState&) const;
    int newValue(const NumEffectState& new_state, Move moved, int old_value) const;

    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    double differential(const NumEffectState& state, size_t index) const;
    void showSummary(std::ostream&) const;
    size_t lambdaStart() const { return 1; };

    static int index(const NumEffectState& state, Piece);
    enum { MobilityLimit = 8 };

    class Stack;
    EvalValueStack *newStack(const NumEffectState& state);
    void setRandom();
  };

} // namespace gpsshogi

template <class EvalOrEvalBase>
gpsshogi::
HasWeights<EvalOrEvalBase>::HasWeights(size_t idim) 
  : Weights(idim)
{
}

template <class EvalOrEvalBase>
gpsshogi::
HasWeights<EvalOrEvalBase>::~HasWeights()
{
}

template <class EvalOrEvalBase>
void gpsshogi::HasWeights<EvalOrEvalBase>::
setWeightScale(const double *w, const double& scale) 
{
  for (size_t i=0; i<dim; ++i)
    values[i] = (int)round(w[i]*scale);
}

template <class EvalOrEvalBase>
void gpsshogi::HasWeights<EvalOrEvalBase>::
saveWeight(double *w) const
{
  for (size_t i=0; i<dim; ++i)
    w[i] = values[i];
}

#endif /* GPSSHOGI_LEARN_EVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
