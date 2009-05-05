/* openMidEnding.h
 */
#ifndef _OPENMIDENDING_H
#define _OPENMIDENDING_H

#include "eval/eval.h"

namespace gpsshogi
{
  class OpenMidEndingBase : public Eval
  {
  protected:
    boost::ptr_vector<EvalComponent> flat;
    boost::ptr_vector<EvalComponent> opening;
    boost::ptr_vector<EvalComponent> midgame;
    boost::ptr_vector<EvalComponent> endgame;
    boost::ptr_vector<EvalComponentTri> triple;
  private:
    size_t dim, max_active;
    bool progress_max_16;
  protected:
    explicit OpenMidEndingBase(bool progress_max_16);
    ~OpenMidEndingBase();
    /** call once in constructor of subclass, after all EvalComponents added */
    void addFinished();
  public:
    int progressMax() const;
    int progress(const NumEffectState &state) const;
    int progress(int progress_value) const;

    int eval(const NumEffectState&) const;
    int newValue(const NumEffectState& new_state, Move moved, int old_value) const;

    bool load(const char *filename);
    void save(const char *filename) const;
    void setWeight(const double*);
    void saveWeight(double*) const;

    int flatValue(size_t index) const {
      for (size_t i=0; i<flat.size(); ++i) {
	if (index < flat[i].dimension())
	  return flat[i].value(index);
	index -= flat[i].dimension();
      }
      for (size_t i=0; i<opening.size(); ++i) {
	if (index < opening[i].dimension())
	  return opening[i].value(index);
	index -= opening[i].dimension();
      }
      for (size_t i=0; i<midgame.size(); ++i) {
	if (index < midgame[i].dimension())
	  return midgame[i].value(index);
	index -= midgame[i].dimension();
      }
      for (size_t i=0; i<endgame.size(); ++i) {
	if (index < endgame[i].dimension())
	  return endgame[i].value(index);
	index -= endgame[i].dimension();
      }
      for (size_t i=0; i<triple.size(); ++i) {
	if (index < triple[i].dimension())
	  return triple[i].value(index);
	index -= triple[i].dimension();
      }
      assert(0);
      return 0;
    }
    void add(int index, int delta) {
      for (size_t i=0; i<flat.size(); ++i) {
	if (index < flat[i].dimension())
	  return flat[i].add(index, delta);
	index -= flat[i].dimension();
      }
      for (size_t i=0; i<opening.size(); ++i) {
	if (index < opening[i].dimension())
	  return opening[i].add(index, delta);
	index -= opening[i].dimension();
      }
      for (size_t i=0; i<midgame.size(); ++i) {
	if (index < midgame[i].dimension())
	  return midgame[i].add(index, delta);
	index -= midgame[i].dimension();
      }
      for (size_t i=0; i<endgame.size(); ++i) {
	if (index < endgame[i].dimension())
	  return endgame[i].add(index, delta);
	index -= endgame[i].dimension();
      }
      for (size_t i=0; i<triple.size(); ++i) {
	if (index < triple[i].dimension())
	  return triple[i].add(index, delta);
	index -= triple[i].dimension();
      }
      assert(0);
    }
    
    size_t dimension() const {
      return dim;
    }
    size_t lambdaStart() const { return osl::PTYPE_SIZE; };
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    void setRandom();

    size_t maxActive() const;

    int pieceValue(const NumEffectState& state, Piece p) const;
    bool hasPieceValue() const;
    void showEvalSummary(const NumEffectState&) const;
    int pawnValue() const;

    class Stack;
    friend class Stack;
    EvalValueStack *newStack(const NumEffectState& state);
    // for debug
    int progressIndependentValue(const NumEffectState& state) const;
    int openingValue(const NumEffectState& state) const;
    int endgameValue(const NumEffectState& state) const;
    int midgameValue(const NumEffectState& state) const;
  };

  class OpenMidEndingForTest : public OpenMidEndingBase
  {
  public:
    explicit OpenMidEndingForTest(int richness);
    ~OpenMidEndingForTest();
  };
  
  class KOpenMidEnding : public OpenMidEndingBase
  {
  public:
    KOpenMidEnding();
    ~KOpenMidEnding();
  };

  class StableOpenMidEnding : public OpenMidEndingBase
  {
  public:
    StableOpenMidEnding();
    ~StableOpenMidEnding();
  };
}

#endif /* _OPENMIDENDING_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
