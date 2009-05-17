/* progressFeature.h
 */
#ifndef _PROGRESSFEATURE_H
#define _PROGRESSFEATURE_H

#include "eval/eval.h"
#include "osl/eval/experimental/testEval.h"
#include <algorithm>
namespace gpsshogi
{
  class ProgressFeatureBase : public Eval
  {
  protected:
    boost::ptr_vector<EvalComponent> all;
    int max_progress;
    size_t dim, max_active;
  public:
    ProgressFeatureBase();
    ~ProgressFeatureBase();

    virtual double meanAbsProgress() const=0;
  protected:
    /** call once in constructor of subclass, after all EvalComponents added */
    void addFinished();
  public:
    int progress(const NumEffectState&) const;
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
      return max_progress;
    }
    void add(int index, int delta) {
      for (size_t i=0; i<all.size(); ++i) {
	if (index < (int)all[i].dimension())
	  return all[i].add(index, delta);
	index -= all[i].dimension();
      }
      max_progress += delta;
    }
    size_t dimension() const { return dim; }
    size_t lambdaStart() const { return osl::PTYPE_SIZE; };
    void features(const NumEffectState&, double& value,
		  vector<std::pair<int, double> >&, int) const;
    void showSummary(std::ostream&) const;
    void showAll(std::ostream&) const;
    void setRandom();

    size_t maxActive() const;
    int pawnValue() const;

    int maxProgress() const { return max_progress; }

    class Stack;
    friend class Stack;
    EvalValueStack *newStack(const NumEffectState& state);
    static int compose(int progress, int progress_max, int independent, int opening, int midgame, int endgame)
    {
      const int c = progress_max/2;
      progress = std::max(std::min(progress, progress_max), 0);
      int sum = independent * progress_max;
      if (progress < c) 
      {
	sum += opening * 2*(c - progress);
	sum += midgame * 2*progress;
      }
      else 
      {
	sum += midgame * 2*(progress_max - progress);
	sum += endgame * 2*(progress - c);
      }
      return sum;
    }
  };
  
  class NullProgressFeatureEval : public ProgressFeatureBase
  {
  public:
    NullProgressFeatureEval();
    ~NullProgressFeatureEval();
    double meanAbsProgress() const;
  };
  class HandProgressFeatureEval : public ProgressFeatureBase
  {
    struct HandProgress;
  public:
    HandProgressFeatureEval();
    ~HandProgressFeatureEval();
    double meanAbsProgress() const;
  };

  class EffectProgressFeatureEval : public ProgressFeatureBase
  {
  public:
    EffectProgressFeatureEval();
    ~EffectProgressFeatureEval() { }
    double meanAbsProgress() const;
  };

  class StableEffectProgressFeatureEval : public ProgressFeatureBase
  {
  public:
    StableEffectProgressFeatureEval();
    ~StableEffectProgressFeatureEval() { }
    double meanAbsProgress() const;
    void setWeight(const double*);
  };

  class Null5x3Type { };
  template <class L, class R>
  struct Feature5x3List
  {
  };

  template <class FeatureList>
  struct FeatureDimension;
  template <>
  struct FeatureDimension<Null5x3Type>
  {
    enum { value = 0 };
  };
  template <class Head, class Tail>
  struct FeatureDimension<Feature5x3List<Head, Tail> >
  {
    enum { value = Head::DIM + FeatureDimension<Tail>::value };
  };

  struct Effect5x3Util
  {
    template <class Null5x3Type>
    static void featuresEachBlack(
      Null5x3Type,
      Position king, Position target,
      int attack_count, int defense_count,
      int offset,
      IndexCacheI<MaxActiveWithDuplication> &out)
    {
    }
    template <class Null5x3Type>
    static void featuresEachWhite(
      Null5x3Type,
      Position king, Position target,
      int attack_count, int defense_count,
      int offset,
      IndexCacheI<MaxActiveWithDuplication> &out)
    {
    }

    template <class Head, class Tail>
    static void featuresEachBlack(
      Feature5x3List<Head, Tail>,
      Position king, Position target,
      int attack_count, int defense_count,
      int offset,
      IndexCacheI<MaxActiveWithDuplication> &out)
    {
      Head::template features<BLACK>(king, target,
				       attack_count, defense_count,
				       offset, out);
      featuresEachBlack(Tail(), king, target,
			attack_count, defense_count, offset + Head::DIM, out);
    }

    template <class Head, class Tail>
    static void featuresEachWhite(
      Feature5x3List<Head, Tail>,
      Position king, Position target,
      int attack_count, int defense_count,
      int offset,
      IndexCacheI<MaxActiveWithDuplication> &out)
    {
      Head::template features<WHITE>(king, target,
				       attack_count, defense_count,
				       offset, out);
      featuresEachWhite(Tail(), king, target,
			attack_count, defense_count, offset + Head::DIM, out);
    }

    template <osl::Player Defense, typename Features>
    static void effect5x3(const osl::state::NumEffectState &state,
			  int offset,
			  IndexCacheI<MaxActiveWithDuplication> &out)
    {
      const Position king = state.getKingPosition<Defense>();
      const Position center = Centering5x3::adjustCenter(king);
      const int min_x = center.x() - 2;
      const int min_y = center.y() - 1;

      for (int dx=0; dx<5; ++dx)
      {
	for (int dy=0; dy<3; ++dy)
	{
	  const Position target(min_x+dx,min_y+dy);
	  const NumBitmapEffect effect = state.getEffect(target);
	  const int attack_count =
	    effect.countEffect(PlayerTraits<Defense>::opponent);
	  const int defense_count = effect.countEffect(Defense);
	  if (Defense == BLACK)
	  {
	    featuresEachBlack(Features(), king, target,
			 attack_count, defense_count,
			 offset, out);
	  }
	  else
	  {
	    featuresEachWhite(Features(), king, target,
			      attack_count, defense_count,
			      offset, out);
	  }
	}
      }
    }

    template <typename Features>
    static void featuresAll(
      const osl::state::NumEffectState &state,
      IndexCacheI<MaxActiveWithDuplication> &out)
    {
      effect5x3<BLACK, Features>(state, 0, out);
      effect5x3<WHITE, Features>(state, 0, out);
    }
  };

  class Effect5x3T
  {
  private:
    template <Player P>
    static int index(Position king, Position target)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return x_diff * 5 + y_diff;
    }
  public:
    enum { DIM = 25 };
    template <Player Defense>
    static void features(Position king, Position target,
			 int attack_count, int defense_count,
			 int offset,
			 IndexCacheI<MaxActiveWithDuplication> &out)
    {
      if (attack_count != 0)
      {
	out.add(index<Defense>(king, target) + offset, attack_count);
      }
    }
  };

  class Effect5x3D
  {
  private:
    template <Player P>
    static int index(Position king, Position target)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return x_diff * 5 + y_diff;
    }
  public:
    enum { DIM = 25 };
    template <Player Defense>
    static void features(Position king, Position target,
			 int attack_count, int defense_count,
			 int offset,
			 IndexCacheI<MaxActiveWithDuplication> &out)
    {
      if (defense_count != 0)
      {
	out.add(index<Defense>(king, target) + offset, defense_count);
      }
    }
  };

  class Effect5x3KXT
  {
  private:
    template <Player P>
    static int index(Position king, Position target)
    {
      int target_x = (king.x() > 5 ? 10 - king.x() : king.x()); // [1, 5]
      int x_diff = king.x() - target.x(); // [-4, 4]
      if (P == BLACK && king.x() >= 6)
      {
	x_diff = -x_diff;
      }
      else if (P == WHITE && king.x() >= 5)
      {
	x_diff = -x_diff;
      }
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return ((x_diff + 4) * 5 + y_diff) * 5 + target_x - 1;
    }
  public:
    enum { DIM = 225 };
    template <Player Defense>
    static void features(Position king, Position target,
			 int attack_count, int defense_count,
			 int offset,
			 IndexCacheI<MaxActiveWithDuplication> &out)
    {
      if (attack_count != 0)
      {
	out.add(index<Defense>(king, target) + offset, attack_count);
      }
    }
  };

  class Effect5x3KYT
  {
  private:
    template <Player P>
    static int index(Position king, Position target)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      const int king_y = (P == BLACK ? king.y() : 10 - king.y()); // [1, 9]
      return (x_diff * 5 + y_diff) * 9 + king_y - 1;
    }
  public:
    enum { DIM = 225 };
    template <Player Defense>
    static void features(Position king, Position target,
			 int attack_count, int defense_count,
			 int offset,
			 IndexCacheI<MaxActiveWithDuplication> &out)
    {
      if (attack_count != 0)
      {
	out.add(index<Defense>(king, target) + offset, attack_count);
      }
    }
  };

  class Effect5x3PerEffectT
  {
  private:
    template <Player P>
    static int index(Position king, Position target,
		     int count)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return x_diff * 5 + y_diff + std::min(8, count) * 25;
    }
  public:
    enum { DIM = 225 };
    template <Player Defense>
    static void features(Position king, Position target,
			 int attack_count, int defense_count,
			 int offset,
			 IndexCacheI<MaxActiveWithDuplication> &out)
    {
      out.add(index<Defense>(king, target, attack_count) + offset, 1);
    }
  };

  class Effect5x3PerEffectDT
  {
  private:
    template <Player P>
    static int index(Position king, Position target,
		     int count)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return x_diff * 5 + y_diff + std::min(8, count) * 25;
    }
  public:
    enum { DIM = 225 };
    template <Player Defense>
    static void features(Position king, Position target,
			 int attack_count, int defense_count,
			 int offset,
			 IndexCacheI<MaxActiveWithDuplication> &out)
    {
      out.add(index<Defense>(king, target, defense_count) + offset, 1);
    }
  };

  class Effect5x3PerEffectYT
  {
  private:
    template <Player P>
    static int index(Position king, Position target,
		     int count)
    {
      const int king_y = (P == BLACK ? king.y() : 10 - king.y());
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return king_y - 1 + 9 * (x_diff * 5 + y_diff + std::min(8, count) * 25);
    }
  public:
    enum { DIM = 2025 };
    template <Player Defense>
    static void features(Position king, Position target,
			 int attack_count, int defense_count,
			 int offset,
			 IndexCacheI<MaxActiveWithDuplication> &out)
    {
      out.add(index<Defense>(king, target, attack_count) + offset, 1);
    }
  };

  typedef Feature5x3List<
    Effect5x3T,
    Feature5x3List<
      Effect5x3KXT,
      Feature5x3List<
	Effect5x3KYT,
	Feature5x3List<
	  Effect5x3D,
	  Feature5x3List<
	    Effect5x3PerEffectT,
	    Feature5x3List<
	      Effect5x3PerEffectDT,
	      Feature5x3List<
		Effect5x3PerEffectYT, Null5x3Type> > > > > > >
  Effect5x3List;
  class Effect5x3Features : public EvalComponent
  {
  public:
    Effect5x3Features() :
      EvalComponent(FeatureDimension<Effect5x3List>::value) { } 
    int eval(const osl::state::NumEffectState& state) const
    {
      IndexCacheI<MaxActiveWithDuplication> values;
      Effect5x3Util::featuresAll<Effect5x3List>(state, values);
      int result = 0;
      for (size_t i = 0; i < values.size(); ++i)
      {
	result += values[i].second * value(values[i].first);
      }
      return result;
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      IndexCacheI<MaxActiveWithDuplication> values;
      Effect5x3Util::featuresAll<Effect5x3List>(state, values);
      FixedCapacityVector<std::pair<int, int>, MaxActiveWithDuplication> uniq;
      values.uniqWrite(uniq, 0);
      value = 0.0;
      for (size_t i = 0; i < uniq.size(); ++i)
      {
	out.push_back(std::make_pair(uniq[i].first, uniq[i].second + offset));
	value += uniq[i].second * this->value(uniq[i].first);
      }
    }
    const std::string name() const
    {
      return "Effect5x3Features";
    }
  };
}

#endif /* _PROGRESSFEATURE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
