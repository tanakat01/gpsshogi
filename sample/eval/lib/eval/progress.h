#ifndef _PROGRESS_H
#define _PROGRESS_H

#include "eval/pieceFeature.h"
#include "osl/state/numEffectState.h"
#include "osl/stl/vector.h"
#include "osl/progress/progress16.h"

namespace gpsshogi
{
  class ProgressRichEvalBase : public Eval
  {
  protected:
    boost::ptr_vector<EvalComponent> opening;
    boost::ptr_vector<EvalComponent> endgame;
    boost::ptr_vector<EvalComponent> all;
    boost::ptr_vector<EvalComponentBoth> both;
  private:
    size_t dim, max_active;
  protected:
    ProgressRichEvalBase();
    ~ProgressRichEvalBase();
    /** call once in constructor of subclass, after all EvalComponents added */
    void addFinished();

    virtual int progressMax() const;
    virtual int progress(const NumEffectState &state) const;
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
      for (size_t i=0; i<opening.size(); ++i) {
	if (index < opening[i].dimension())
	  return opening[i].value(index);
	index -= opening[i].dimension();
      }
      for (size_t i=0; i<endgame.size(); ++i) {
	if (index < endgame[i].dimension())
	  return endgame[i].value(index);
	index -= endgame[i].dimension();
      }
      for (size_t i=0; i<both.size(); ++i) {
	if (index < both[i].dimension())
	  return both[i].value(index);
	index -= both[i].dimension();
      }
      assert(0);
      return 0;
    }
    void add(int index, int delta) {
      for (size_t i=0; i<opening.size(); ++i) {
	if (index < (int)opening[i].dimension())
	  return opening[i].add(index, delta);
	index -= opening[i].dimension();
      }
      for (size_t i=0; i<all.size(); ++i) {
	if (index < (int)all[i].dimension())
	  return all[i].add(index, delta);
	index -= all[i].dimension();
      }
      for (size_t i=0; i<endgame.size(); ++i) {
	if (index < (int)endgame[i].dimension())
	  return endgame[i].add(index, delta);
	index -= endgame[i].dimension();
      }
      for (size_t i=0; i<both.size(); ++i) {
	if (index < (int)both[i].dimension())
	  return both[i].add(index, delta);
	index -= both[i].dimension();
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
  };

  class ProgressTestProgressEvalBase : public ProgressRichEvalBase
  {
    bool progress_max_16;
  public:
    explicit ProgressTestProgressEvalBase(bool progress_max_16);
    ~ProgressTestProgressEvalBase() { }
  protected:
    int progressMax() const;
    int progress(const NumEffectState &state) const;
  };

  class ProgressRichEval : public ProgressRichEvalBase
  {
  public:
    ProgressRichEval(int richness);
    ~ProgressRichEval();
  };
  class KProgressRichEval : public ProgressRichEvalBase
  {
  public:
    KProgressRichEval(int richness);
    ~KProgressRichEval();
  };
  
  class ProgressKingTable : public ProgressRichEvalBase
  {
  public:
    ProgressKingTable();
    ~ProgressKingTable() { }
  };

  class StableTestEval : public ProgressTestProgressEvalBase
  {
  public:
    StableTestEval();
    ~StableTestEval() { }
  };

  class YProgressProgress : public ProgressTestProgressEvalBase
  {
  public:
    YProgressProgress();
    ~YProgressProgress() { }
  };

  class ProgressBonus : public EvalComponent
  {
  private:
    int effectValue(const osl::state::NumEffectState &state) const;
  public:
    ProgressBonus() : EvalComponent(1) {
    }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "ProgressBonus"; };
  };

  class ProgressBonus2 : public EvalComponent
  {
  private:
    int index(Progress16 black, Progress16 white) const
    {
      return black.value() * 16 + white.value();
    }
  public:
    ProgressBonus2() : EvalComponent(256) { }
    int eval(const osl::state::NumEffectState &state) const;
    int eval(Progress16 black, Progress16 white) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "ProgressBonus2"; };
    size_t maxActive() const { return 1; }
  };

  class ProgressBonusAttackDefense : public EvalComponent
  {
  private:
    int index(Progress16 attack, Progress16 defense) const
    {
      return attack.value() * 16 + defense.value();
    }
  public:
    ProgressBonusAttackDefense() : EvalComponent(256) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    const std::string name() const { return "ProgressBonusAttackDefense"; };
    size_t maxActive() const { return 2; }
  };

  class ProgressBonusAttackDefenseAll : public EvalComponent
  {
  private:
    int index(Progress16 black_attack, Progress16 white_defense,
	      Progress16 white_attack, Progress16 black_defense) const
    {
      return white_attack.value() + 16 * (black_defense.value() +
					  16 * (black_attack.value() * 16 + white_defense.value()));
    }
  public:
    ProgressBonusAttackDefenseAll() : EvalComponent(65536) { }
    int eval(const osl::state::NumEffectState &state) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    const std::string name() const { return "ProgressBonusAttackDefenseAll"; };
    size_t maxActive() const { return 1; }
  };
}

#endif // _PROGRESS_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
