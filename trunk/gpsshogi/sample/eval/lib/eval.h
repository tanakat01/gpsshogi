/* eval.h
 */
#ifndef GPSSHOGI_LEARN_EVAL_H
#define GPSSHOGI_LEARN_EVAL_H

#include "osl/state/numEffectState.h"
#include "osl/misc/carray.h"
#include <iosfwd>

namespace gpsshogi
{
  using namespace osl;

  class Eval
  {
  public:
    virtual ~Eval();
    virtual int eval(const NumEffectState&) const=0;
    virtual bool load(const char *filename)=0;
    virtual void save(const char *filename) const=0;

    virtual int value(int index) const=0;
    virtual void add(int index, int delta)=0;

    virtual size_t dimension() const=0;
    virtual double differential(const NumEffectState&, size_t) const =0;

    virtual void showSummary(std::ostream&) const;
  };

  class PieceEval : public Eval
  {
    CArray<int,PTYPE_SIZE> values;
  public:
    PieceEval();
    ~PieceEval();
    int eval(const NumEffectState&) const;
    bool load(const char *filename);
    void save(const char *filename) const;

    int value(int index) const
    {
      return values[index];
    }
    void add(int index, int delta)
    {
      values[index] += delta;
    }
    
    size_t dimension() const;
    double differential(const NumEffectState& state, size_t index) const;
    void showSummary(std::ostream&) const;
  };
} // namespace gpsshogi

#endif /* GPSSHOGI_LEARN_EVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
