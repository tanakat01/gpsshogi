/* analyzer.h
 */
#ifndef GPSSHOGI_LEARN_ANALYZER_H
#define GPSSHOGI_LEARN_ANALYZER_H

#include "instanceData.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/doUndoMoveStack.h"
#include "osl/container/moveVector.h"
#include "osl/stat/average.h"

#include <boost/shared_ptr.hpp>
#include <cmath>

namespace gpsshogi
{
  using namespace osl;
  
  struct MoveData
  {
    typedef vector<std::pair<int,double> > vector_t;

    int value, piece_value;
    vector_t diffs;
    explicit MoveData() : value(0), piece_value(0)
    {
    }
    void clear()
    {
      diffs.clear();
    }
    void sort();
  };
  std::ostream& operator<<(std::ostream& os, const MoveData& md);
  class Eval;
  class Quiesce;
  struct SigmoidUtil
  {
    static const double eps = 0.00001;
    static double tx(double x, double pawn) 
    {
      return 1.0/(1.0+exp(-x*3.0/pawn));
    }
    /** differential of tx */
    static double tpx(double x, double pawn) 
    {
      const double v = tx(x, pawn);
      return 3.0/pawn*v*(1.0-v);
    }
  };
  /** helper for Analyzer */
  class PairAnalyzer : protected SigmoidUtil
  {
  protected:
    Eval *eval;
  public:
    const size_t dimension;
    PairAnalyzer(Eval *);
    virtual ~PairAnalyzer();
    virtual void analyzePair(int turn_coef, double coef, 
			     const MoveData& selected,
			     const MoveData& sibling)=0;
    virtual void merge(const PairAnalyzer&);
    virtual void update(int delta);
    virtual void reset();
  };
  /** main code for Analyzer */
  class RealAnalyzer : public PairAnalyzer
  {
    /** average of partial differential of J */
    vector<stat::Average> total;
    stat::Average errors;    
  public:
    RealAnalyzer(Eval *e);
    ~RealAnalyzer();
    void analyzePair(int turn_coef, double coef, 
		     const MoveData& selected,
		     const MoveData& sibling);
    void merge(const PairAnalyzer& a);
    void update(int delta);
    void reset();

    double averageErrors() const { return errors.getAverage(); }
    size_t numInstances() const { return errors.numElements(); }
  };
  /** write down x matrix */
  class LogAnalyzer : public PairAnalyzer
  {
    const char *name_x, *name_y;
    FILE *fx, *fy;
    size_t lines_x, lines_y;
    bool add_piece_value;
  public:
    LogAnalyzer(Eval *e, const char *filename_x, const char *filename_y);
    ~LogAnalyzer();

    void analyzePair(int turn_coef, double coef, 
		     const MoveData& selected, const MoveData& sibling);
  };

  /** framework of analyses of sibling relation */
  class Analyzer : protected SigmoidUtil
  {
    const size_t dimension;
    Eval *eval;			// acquaintance
    PairAnalyzer *analyzer;	// acquaintance
  public:
    explicit Analyzer(Eval *, PairAnalyzer*);
    ~Analyzer();

    /** state から pv をたどり偏微分する.  state は関数を出る時に元に戻る */
    void analyzeLeaf(NumEffectState& state, 
		     const MoveVector& pv, int value,
		     MoveData& data) const;

    /** selected が棋譜の指手，他は兄弟 */
    void analyzePair(const MoveData& selected,
		     const MoveVector& pv_selected,
		     NumEffectState& state, 
		     const MoveVector& pv, int value);

    void analyzePosition(Quiesce&, NumEffectState& state, Move best_move);
    void analyzeRecord(NumEffectState& initial, const vector<Move>&);
    void update(int delta);

    void merge(const Analyzer& other);
    void reset();

    static void analyzeLeaf(NumEffectState& state, 
			    const MoveVector& pv, Eval&,
			    MoveData& data);
    static void makeLeaf(DoUndoMoveStack<NumEffectState>& stack, NumEffectState& state,
			 const MoveVector& pv);

    static boost::shared_ptr<InstanceData> 
    makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling,
		 const vector<size_t>& frequency, int min_frequency);
    static boost::shared_ptr<InstanceData> 
    makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling);
    static void
    makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling,
		 const vector<size_t>& frequency, int min_frequency, InstanceData& out);
    static void
    makeInstance(double turn_coef, const MoveData& selected, const MoveData& sibling,
		 InstanceData& out);
    static void
    makeInstanceOne(double turn_coef, const MoveData& data, 
		    const vector<size_t>& frequency, int min_frequency, InstanceData& out);
  };
}

#endif /* GPSSHOGI_LEARN_ANALYZER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
