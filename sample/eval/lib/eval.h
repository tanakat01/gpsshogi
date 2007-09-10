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
  };

  class KingEval : public HasWeights<EvalBase>
  {
  public:
    KingEval();
    ~KingEval();
    int eval(const NumEffectState&) const;

    void setWeight(const double*);

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    static int index(Piece);
    static int index(Position);
  };

  class AttackEval : public HasWeights<EvalBase>
  {
  public:
    enum { DIM = 17*9*PTYPE_SIZE };
    AttackEval();
    ~AttackEval();
    int eval(const NumEffectState&) const;

    void setWeight(const double*);

    void features(const NumEffectState&, double& value,
    		  vector<std::pair<int, double> >&, int) const;

    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    static int index(Piece, Piece);
    static int index(Position, Position, Ptype);
  };

  class RichEval : public Eval
  {
    PieceEval piece;
    boost::ptr_vector<HasWeights<EvalBase> > others;
  public:
    RichEval();
    ~RichEval();
    int eval(const NumEffectState&) const;
    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);

    int value(int index) const {
      int pdim = piece.dimension();
      if (index < pdim)
	return piece.value(index);
      index -= pdim;
      for (size_t i=0; i<others.size(); ++i) {
	if (index < (int)others[i].dimension())
	  return others[i].value(index);
	index -= others[i].dimension();
      }
      assert(0);
      return 0;
    }
    void add(int index, int delta) {
      int pdim = piece.dimension();
      if (index < pdim)
	piece.add(index, delta);
      index -= pdim;
      for (size_t i=0; i<others.size(); ++i) {
	if (index < (int)others[i].dimension())
	  return others[i].add(index, delta);
	index -= others[i].dimension();
      }
      assert(0);
    }
    
    size_t dimension() const {
      size_t sum = piece.dimension();
      for (size_t i=0; i<others.size(); ++i)
	sum += others[i].dimension();
      return sum;
    }
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
  };

} // namespace gpsshogi

#endif /* GPSSHOGI_LEARN_EVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
