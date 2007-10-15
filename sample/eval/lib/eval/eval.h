/* eval.h
 */
#ifndef GPSSHOGI_LEARN_EVAL_H
#define GPSSHOGI_LEARN_EVAL_H

#include "osl/state/numEffectState.h"
#include "osl/misc/carray.h"
#include "osl/stl/vector.h"
#include <boost/scoped_array.hpp>
#include <boost/ptr_container/ptr_vector.hpp>
#include <utility>
#include <valarray>
#include <iosfwd>

namespace gpsshogi
{
  using namespace osl;

  class EvalBase
  {
  public:
    virtual ~EvalBase();
    virtual int eval(const NumEffectState&) const=0;

    virtual int value(int index) const=0;
    virtual void add(int index, int delta)=0;
    virtual void setWeight(const double*)=0;
    virtual void saveWeight(double*) const=0;

    virtual size_t dimension() const=0;
    virtual void features(const NumEffectState&, double& value,
			  vector<std::pair<int, double> >&, int offset) const=0;
    void features(const NumEffectState& state, double& value,
		  vector<std::pair<int, double> >& out) const
    {
      features(state, value, out, 0);
    }

    virtual void showSummary(std::ostream&) const;
    virtual void showAll(std::ostream&) const;
  };

  class Eval : public EvalBase
  {
  public:
    virtual bool load(const char *filename)=0;
    virtual void save(const char *filename) const=0;
    virtual size_t lambdaStart() const=0;
  };

  template <class EvalOrEvalBase>
  class HasWeights : public EvalOrEvalBase
  {
  protected:
    std::valarray<int> values;
    size_t dim;
  public:
    HasWeights(size_t dim);
    ~HasWeights();
    
    int value(int index) const
    {
      return values[index];
    }
    void add(int index, int delta)
    {
      values[index] += delta;
    }
    void setWeightScale(const double*, const double& scale);
    void setWeight(const double *w)
    {
      setWeightScale(w, 1.0);
    }
    void saveWeight(double*) const;
    size_t dimension() const { return dim; }
  };

  class PieceEval : public HasWeights<Eval>
  {
  public:
    PieceEval();
    ~PieceEval();
    int eval(const NumEffectState&) const;
    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    double differential(const NumEffectState& state, size_t index) const;
    void showSummary(std::ostream&) const;
    size_t lambdaStart() const { return dimension(); };
  };

  class RichEval : public Eval
  {
    PieceEval piece;
    boost::ptr_vector<HasWeights<EvalBase> > others;
    bool fix_piece;
    size_t dim;
  public:
    RichEval(int richness, bool fix_piece=false);
    ~RichEval();
    int eval(const NumEffectState&) const;
    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    void saveWeight(double*) const;

    int value(int index) const {
      if (fix_piece) {
	if (index == 0)
	  return 1;
	--index;
      } else {
	int pdim = piece.dimension();
	if (index < pdim)
	  return piece.value(index);
	index -= pdim;
      }
      for (size_t i=0; i<others.size(); ++i) {
	if (index < (int)others[i].dimension())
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
  };

  class ProgressEval : public HasWeights<Eval>
  {
  public:
    ProgressEval();
    ~ProgressEval();
    int eval(const NumEffectState&) const;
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
  };

} // namespace gpsshogi

template <class EvalOrEvalBase>
gpsshogi::
HasWeights<EvalOrEvalBase>::HasWeights(size_t idim)
  : values(idim), dim(idim)
{
  std::fill(&values[0], &values[0]+dim, 0);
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
    values[i] = (int)(w[i]*scale);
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
