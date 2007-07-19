/* eval.h
 */
#ifndef GPSSHOGI_LEARN_EVAL_H
#define GPSSHOGI_LEARN_EVAL_H

#include "osl/state/numEffectState.h"
#include "osl/misc/carray.h"
#include "osl/stl/vector.h"
#include <utility>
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
    virtual void setWeight(const double*)=0;

    virtual size_t dimension() const=0;
    virtual void features(const NumEffectState&, double& value,
			  vector<std::pair<int, double> >&) const=0;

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
    void setWeight(const double*);

    int value(int index) const
    {
      return values[index];
    }
    void add(int index, int delta)
    {
      values[index] += delta;
    }
    
    size_t dimension() const;
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&) const;
    double differential(const NumEffectState& state, size_t index) const;
    void showSummary(std::ostream&) const;
  };

#if 0
  class KingEval : public Eval
  {
    static const int NumKingPairs = Position::SIZE*Position::SIZE*PTYPEO_SIZE;
    CArray<int,NumKingPairs*2+PTYPE_SIZE> values;
  public:
    KingEval();
    ~KingEval();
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
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&) const;
    void showSummary(std::ostream&) const;

    static size_t index(Player king_player, Position king, Position other, 
			PtypeO ptypeo)
    {
      size_t result = PTYPE_SIZE;
      if (king_player == WHITE)
	result += NumKingPairs;
      result += (king.index()*Position::SIZE+other.index())*PTYPEO_SIZE
	+ ptypeOIndex(ptypeo);
      return result;
    }
  };
#endif
} // namespace gpsshogi

#endif /* GPSSHOGI_LEARN_EVAL_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
