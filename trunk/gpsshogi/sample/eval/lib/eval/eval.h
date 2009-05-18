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
#include <boost/scoped_ptr.hpp>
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

    virtual void setWeight(const double*)=0;
    virtual void saveWeight(double*) const=0;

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
    virtual int flatValue(size_t index) const=0;
    virtual size_t dimension() const=0;
    virtual size_t maxActive() const;

    virtual EvalValueStack *newStack(const NumEffectState& state)=0;
    virtual void features(const NumEffectState&, double& value,
			  vector<std::pair<int, double> >&, int offset) const=0;
    void features(const NumEffectState& state, double& value,
		  vector<std::pair<int, double> >& out) const
    {
      features(state, value, out, 0);
    }
  };

  typedef osl::eval::experimental::Weights Weights;
  typedef osl::eval::experimental::MultiWeights MultiWeights;

  template <class EvalOrEvalBase>
  class HasWeights : public EvalOrEvalBase, public Weights
  {
  public:
    explicit HasWeights(size_t dim=0);
    ~HasWeights();
    
    int value(size_t index) const { return Weights::value(index); }
    size_t dimension() const { return Weights::dimension(); }
    virtual size_t maxActive() const;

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

    int flatValue(size_t index) const { return HasWeights<Eval>::value(index); }
    int value(PtypeO ptypeo) const { 
      const int v = flatValue(getPtype(ptypeo));
      return getOwner(ptypeo) == BLACK ? v : -v;
    }
    int value(Ptype ptype) const { return flatValue(ptype); }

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
    virtual void features(const NumEffectState&, double& value,
			  vector<std::pair<int, double> >&, int offset) const=0;
  };

  enum { MaxActiveWithDuplication = 2048 }; // XXX: MaxActive + alpha
  class FeaturesOneNonUniq
  {
    size_t one_dim;
  public:
    explicit FeaturesOneNonUniq(size_t dim) : one_dim(dim) {}
    virtual ~FeaturesOneNonUniq();
    virtual void featuresOneNonUniq(const NumEffectState &state,
				    IndexCacheI<MaxActiveWithDuplication> &out) const=0;
    typedef FixedCapacityVector<std::pair<int, int>, MaxActiveWithDuplication> features_one_t;
    virtual void featuresOne(const NumEffectState &state, features_one_t&out) const
    {
      IndexCacheI<MaxActiveWithDuplication> features;
      featuresOneNonUniq(state, features);
      features.uniqWrite(out, 0);
    }
    virtual const std::string name() const=0;
    virtual size_t maxActive() const;
    size_t dimension() const { return one_dim; }
    virtual void showSummary(const Weights&, std::ostream &os) const;
    virtual void showAllOne(const Weights&,
			    int n,
			    std::ostream &os) const;
    virtual int pieceValue(const NumEffectState&, Piece) const;
  };

  template <int N>
  class EvalComponentMulti : public HasWeights<EvalBase>
  {
    boost::scoped_ptr<FeaturesOneNonUniq> delegate;
  public:
    enum { Stages=N }; 
    explicit EvalComponentMulti(FeaturesOneNonUniq *f) 
      : HasWeights<EvalBase>(f->dimension() * Stages),
	one_dim(f->dimension())
    {
      delegate.reset(f);
    }
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &out) const
    {
      delegate->featuresOneNonUniq(state, out);
    }
    const std::string name() const { return delegate->name(); }
    size_t maxActive() const { return delegate->maxActive()*Stages; }
    size_t maxActiveOne() const { return delegate->maxActive(); }
    void showSummary(std::ostream &os) const { delegate->showSummary(*this, os); };
    void showAll(std::ostream &os) const
    {
      for (int i = 0; i < N; ++i)
      {
	delegate->showAllOne(*this, i, os);
      };
    }
    CArray<int, Stages> evalMulti(const NumEffectState &state) const
    {
      CArray<int, Stages> result;
      result.fill(0);
      IndexCacheI<MaxActiveWithDuplication> values; 
      featuresOneNonUniq(state, values);
      for (size_t i = 0; i < values.size(); ++i)
      {
	for (int j=0; j<Stages; ++j)
	  result[j] += values[i].second * stageValue(values[i].first, j);
      }
      return result;
    }
    CArray<int, Stages> evalWithUpdateMulti(
      const NumEffectState& state,
      Move /*moved */,
      const CArray<int, Stages> &/*last_values*/) const
    {
      return evalMulti(state);
    }
  protected:
    void featuresOne(const NumEffectState &state,
		     FixedCapacityVector<std::pair<int, int>, MaxActiveWithDuplication>&out) const
    {
      delegate->featuresOne(state, out);
    }
    int stageValue(int index, int stage) const { return value(index + one_dim*stage); }
    int one_dim;
  private:
    virtual int eval(const NumEffectState &state) const { return 0;}
    virtual int evalWithUpdate(const NumEffectState& state, Move moved, int last_value) const { return 0; }
    virtual void features(const NumEffectState&, double& value,
			  vector<std::pair<int,double> >&, int) const { }
  };
  class EvalComponentBoth : public EvalComponentMulti<2>
  {
  public:
    explicit EvalComponentBoth(FeaturesOneNonUniq *f) : EvalComponentMulti<2>(f)
    {
    }
    ~EvalComponentBoth();
    virtual CArray<int, 2> evalBoth(const NumEffectState &state) const
    {
      return evalMulti(state);
    }
    virtual CArray<int, 2> evalWithUpdateBoth(
      const NumEffectState& state,
      Move moved,
      const CArray<int, 2> & last_values) const
    {
      return evalWithUpdateMulti(state, moved, last_values);
    }
    void featuresBoth(const NumEffectState &state,
		      CArray<double, 2>& value,
		      vector<std::pair<int,double> > &diffs,
		      int offset,
		      int progress, int progress_max) const
    {
      value.fill(0);
      FixedCapacityVector<std::pair<int, int>, MaxActiveWithDuplication> values;
      featuresOne(state, values);

      FixedCapacityVector<std::pair<int, int>, MaxActiveWithDuplication> delay_diffs;
      for (size_t i = 0; i < values.size(); ++i)
      {
	diffs.push_back(std::make_pair(values[i].first + offset,
				       values[i].second * (progress_max - progress)));
	delay_diffs.push_back(std::make_pair(values[i].first + offset + one_dim,
				       values[i].second * progress));
	value[0] += values[i].second * openingValue(values[i].first);
	value[1] += values[i].second * endgameValue(values[i].first);
      }
      diffs.insert(diffs.end(), delay_diffs.begin(), delay_diffs.end());
    }
    int openingValue(int i) const { return stageValue(i, 0); }
    int endgameValue(int i) const { return stageValue(i, 1); }
  };

  class EvalComponentQuad : public EvalComponentMulti<4>
  {
  public:
    explicit EvalComponentQuad(FeaturesOneNonUniq *f) : EvalComponentMulti<4>(f)
    {
    }
    virtual CArray<int, 4> evalQuad(const NumEffectState &state) const
    {
      return evalMulti(state);
    }
    virtual CArray<int, 4> evalWithUpdateQuad(
      const NumEffectState& state,
      Move moved,
      const CArray<int, 4> & last_values) const
    {
      return evalWithUpdateMulti(state, moved, last_values);
    }
    void featuresQuad(const NumEffectState &state,
		     CArray<double, 4>& value,
		     vector<std::pair<int, double> > &diffs,
		     int offset,
		     int progress, int progress_max) const
    {
      const int c0 = progress_max/3, c1 = c0*2, w2 = progress_max - c1;
      // [0, c0]  : w2*(opening * (c0 - progress) + midgame * progress)
      // [c0,c1]  : w2*(midgame * (c1 - progress) + midgame2 * (progress-c0))
      // [c1,pmax]: c0*(midgame2 * (pmax - progress) + endgame * (progress - c1))
      value.fill(0);
      FixedCapacityVector<std::pair<int, int>,MaxActiveWithDuplication> values;
      featuresOne(state, values);
#ifndef L1BALL_NO_SORT
      assert(values.size() <= maxActiveOne());
      FixedCapacityVector<std::pair<int, int>, MaxActiveWithDuplication> delay_diffs;
#endif
      for (size_t i = 0; i < values.size(); ++i)
      {
	if (progress < c0) 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset,
					 values[i].second * w2 * (c0 - progress)));
	  std::pair<int,double> midgame = std::make_pair(values[i].first + offset + one_dim,
							 values[i].second * w2 * progress);
#ifdef L1BALL_NO_SORT
	  diffs.push_back(midgame);
#else
	  delay_diffs.push_back(midgame);
#endif
	  value[0] += values[i].second * openingValue(values[i].first);
	  value[1] += values[i].second * midgameValue(values[i].first);
	}
	else if (progress < c1) 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim,
					 values[i].second * w2 * (c1 - progress)));
	  std::pair<int,double> midgame2 = std::make_pair(values[i].first + offset + one_dim*2,
							  values[i].second * w2 * (progress - c0));
#ifdef L1BALL_NO_SORT
	  diffs.push_back(midgame2);
#else
	  delay_diffs.push_back(midgame2);
#endif
	  value[1] += values[i].second * midgameValue(values[i].first);
	  value[2] += values[i].second * midgame2Value(values[i].first);
	}
	else 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim*2,
					 values[i].second * c0 * (progress_max - progress)));
	  std::pair<int,double> endgame = std::make_pair(values[i].first + offset + one_dim*3,
							 values[i].second * c0 * (progress - c1));
#ifdef L1BALL_NO_SORT
	  diffs.push_back(endgame);
#else
	  delay_diffs.push_back(endgame);
#endif
	  value[2] += values[i].second * midgame2Value(values[i].first);
	  value[3] += values[i].second * endgameValue(values[i].first);
	}
      }
#ifndef L1BALL_NO_SORT
      diffs.insert(diffs.end(), delay_diffs.begin(), delay_diffs.end());
#endif
    }
    int openingValue(int i) const { return stageValue(i, 0); }
    int midgameValue(int i) const { return stageValue(i, 1); }
    int midgame2Value(int i) const { return stageValue(i, 2); }
    int endgameValue(int i) const { return stageValue(i, 3); }
  };

  class EvalComponentStages
  {
  protected:
    boost::scoped_ptr<FeaturesOneNonUniq> delegate;
    MultiWeights weight;
    size_t one_dim;
  public:
    explicit EvalComponentStages(FeaturesOneNonUniq *f) 
      : weight(f->dimension()), one_dim(weight.oneDimension())
    {
      delegate.reset(f);
    }
    virtual ~EvalComponentStages();
    void featuresOneNonUniq(const NumEffectState &state,
			    IndexCacheI<MaxActiveWithDuplication> &out) const
    {
      delegate->featuresOneNonUniq(state, out);
    }
    const std::string name() const { return delegate->name(); }
    size_t dimension() const { return weight.oneDimension()*MultiInt::size(); }
    size_t maxActive() const { return delegate->maxActive()*MultiInt::size(); }
    size_t maxActiveOne() const { return delegate->maxActive(); }
    int pieceValue(const NumEffectState& state, Piece p) const { return delegate->pieceValue(state, p); }
    void showSummary(std::ostream &os) const { 
      const Weights w = convertToWeights();
      delegate->showSummary(w, os); 
    }
    void showAll(std::ostream &os) const
    {
      const Weights w = convertToWeights();
      for (size_t i = 0; i < MultiInt::size(); ++i)
      {
	delegate->showAllOne(w, i, os);
      };
    }
    MultiInt evalMulti(const NumEffectState &state) const
    {
      MultiInt result;
      IndexCacheI<MaxActiveWithDuplication> values;
      featuresOneNonUniq(state, values);
      for (size_t i = 0; i < values.size(); ++i)
      {
	MultiInt weight = this->weight.value(values[i].first);
	result += multiply(weight, values[i].second);
      }
      return result;
    }
    virtual MultiInt evalWithUpdateMulti(
      const NumEffectState& state,
      Move /*moved */,
      const MultiInt&/*last_values*/) const
    {
      return evalMulti(state);
    }

    // compatibility: 
    // int stageValue(int index, int stage) const { return value(index + one_dim*stage); }
    // value(index + one_dim*stage) == weight.value(index)[stage] }
    void setWeightScale(const double *w, const double& scale);
    int value(size_t index) const { 
      const int index_one = index % one_dim;
      const int stage = index / one_dim;
      return weight.value(index_one)[stage]; 
    }
    const Weights convertToWeights() const;
    void setRandom() { weight.setRandom(); }
    static MultiInt multiply(const MultiInt& a, int b)
    {
      MultiInt result;
      for (int i=0; i<b; ++i)
	result += a;
      for (int i=0; i>b; --i)
	result -= a;
      return result;
    }
    void saveWeight(double *w) const
    {
      for (size_t i=0; i<one_dim*MultiInt::size(); ++i)
	w[i] = value(i);
    }
  public:
    void featuresMulti(const NumEffectState &state,
		       MultiInt& value,
		       vector<std::pair<int, double> > &diffs,
		       int offset,
		       int progress, int progress_max) const
    {
#ifndef L1BALL_NO_SORT
#  errer "not supported"
#endif
      // c = progress_max/2
      // [0, c-1]         : 2*(opening * (c - progress) + mid * progress)
      // [c, progress_max]: 2*(mid * (progress_max - progress) + ending * (progress - c))
      value.clear();
      IndexCacheI<MaxActiveWithDuplication> values;
      featuresOneNonUniq(state, values);
      for (size_t i = 0; i < values.size(); ++i)
      {
	const int c = progress_max/2;
	MultiInt weight = this->weight.value(values[i].first);
	value += multiply(weight, values[i].second);
#ifdef EVAL_QUAD
	if (progress < c0) 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset,
					 values[i].second * w2 * (c0 - progress)));
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim,
					 values[i].second * w2 * progress));
	}
	else if (progress < c1) 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim,
					 values[i].second * w2 * (c1 - progress)));
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim*2,
					 values[i].second * w2 * (progress - c0)));
	}
	else 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim*2,
					 values[i].second * c0 * (progress_max - progress)));
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim*3,
					 values[i].second * c0 * (progress - c1)));
	}
#else
	if (progress < c) 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset,
					 values[i].second * 2 * (c - progress)));
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim,
					 values[i].second * 2 * progress));
	}
	else 
	{
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim,
					 values[i].second * 2 * (progress_max - progress)));
	  diffs.push_back(std::make_pair(values[i].first + offset + one_dim*2,
					 values[i].second * 2 * (progress - c)));
	}
#endif
      }
    }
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

    int flatValue(size_t index) const {
      if (fix_piece) {
	if (index == 0)
	  return 1;
	--index;
      } else {
	size_t pdim = piece.dimension();
	if (index < pdim)
	  return piece.flatValue(index);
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

template <class EvalOrEvalBase>
size_t gpsshogi::HasWeights<EvalOrEvalBase>::
maxActive() const
{
  return dimension();
}

#endif /* GPSSHOGI_LEARN_EVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
