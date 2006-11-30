/* analyzer.h
 */
#ifndef GPSSHOGI_LEARN_ANALYZER_H
#define GPSSHOGI_LEARN_ANALYZER_H

#include "osl/state/numEffectState.h"
#include "osl/container/moveVector.h"
#include "osl/stat/average.h"
#include "osl/stl/vector.h"
#include <cmath>

namespace gpsshogi
{
  using namespace osl;
  
  struct MoveData
  {
    typedef vector<std::pair<int,double> > vector_t;

    int value;
    vector_t diffs;
    explicit MoveData(size_t capacity=0) 
    {
      diffs.reserve(capacity);
    }
    void clear()
    {
      diffs.clear();
    }
    void sort();
  };
  class Eval;
  class Quiesce;
  class Analyzer
  {
    /** average of partial differential of J */
    vector<stat::Average> total;
    stat::Average errors;
    
    const size_t dimension;
    Eval *eval;			// acquaintance
  public:
    explicit Analyzer(Eval *);
    ~Analyzer();

    /** state から pv をたどり偏微分する.  state は関数を出る時に元に戻る */
    void analyzeLeaf(NumEffectState& state, 
		     const MoveVector& pv, int value,
		     MoveData& data) const;

    /** selected が棋譜の指手，他は兄弟 */
    void analyzePair(const MoveData& selected,
		     NumEffectState& state, 
		     const MoveVector& pv, int value);

    void analyzePosition(Quiesce&, NumEffectState& state, Move best_move);
    void analyzeRecord(NumEffectState& initial, const vector<Move>&);
    void update(int delta);

    void merge(const Analyzer& other);
    void reset();

    double averageErrors() const { return errors.getAverage(); }
    size_t numInstances() const { return errors.numElements(); }

    static const double eps = 0.00001;
    static double tx(double x) 
    {
      return 1.0/(1.0+exp(-x*3.0/100.0));
    }
    /** differential of tx */
    static double tpx(double x) 
    {
      const double v = tx(x);
      return 3.0/100.0*v*(1.0-v);
    }
  };
}

#endif /* GPSSHOGI_LEARN_ANALYZER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
