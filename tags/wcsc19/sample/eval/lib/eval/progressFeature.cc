/* progressFeature.cc
 */
#include "eval/progressFeature.h"
#include "osl/eval/experimental/testEval.h"
#include "osl/stl/stack.h"
#include "osl/progress/effect5x3.h"
#include "osl/pieceStand.h"
#include <functional>
#include <numeric>
#include <fstream>
#include <iostream>
#include <cmath>

typedef osl::eval::experimental::TestEval test_eval_t;

gpsshogi::
ProgressFeatureBase::ProgressFeatureBase()
  : max_progress(32)
{
  assert(test_eval_t::initialized());
  static bool initialized = false;
  if (! initialized) {
    test_eval_t::setUp();
    initialized = true;
  }
}

gpsshogi::
ProgressFeatureBase::~ProgressFeatureBase()
{
}

void gpsshogi::
ProgressFeatureBase::addFinished()
{
  dim = max_active = 0;
  for (size_t i = 0; i < all.size(); ++i)
  {
    dim += all[i].dimension();
    max_active += all[i].maxActive();
  }
  // for max_progress
  ++dim;
  ++max_active;
}

size_t gpsshogi::
ProgressFeatureBase::maxActive() const
{
  return max_active;
}

class gpsshogi::ProgressFeatureBase::Stack : public EvalValueStack
{
  const ProgressFeatureBase *eval;
  enum { OthersLimit = 16 };
  struct Entry
  {
    test_eval_t test_eval;
    int eval_value;
    CArray<int,OthersLimit> all;
    explicit Entry(const NumEffectState& state=NumEffectState(SimpleState(HIRATE))) 
      : test_eval(state), eval_value(0) 
    {
    }
  };
  osl::stack<Entry> values;
public:  
  Stack(ProgressFeatureBase *ev, const NumEffectState& state) : eval(ev) { 
    assert((int)eval->all.size() <= OthersLimit);
    Entry e(state);
    int progress = 0;
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] = eval->all[i].eval(state);
      progress += e.all[i];
    }
    int max = eval->maxProgress();
    e.eval_value = compose(progress, max,
			   e.test_eval.progressIndependentValue(),
			   e.test_eval.openingValue(),
			   e.test_eval.midgameValue(),
			   e.test_eval.endgameValue());
    values.push(e);
  }
  void push(const NumEffectState& new_state, Move moved)
  {
    Entry e = values.top();
    e.test_eval.update(new_state, moved);
    int progress = 0;
    for (size_t i=0; i<eval->all.size(); ++i) {
      e.all[i] =
	eval->all[i].evalWithUpdate(new_state, moved, e.all[i]);
      progress += e.all[i];
    }
    int max = eval->maxProgress();
    e.eval_value = compose(progress, max,
			   e.test_eval.progressIndependentValue(),
			   e.test_eval.openingValue(),
			   e.test_eval.midgameValue(),
			   e.test_eval.endgameValue());
    values.push(e);
  }
  void pop() { assert(! values.empty()); values.pop(); }
  int value() const { assert(! values.empty()); return values.top().eval_value; }
};

gpsshogi::EvalValueStack * gpsshogi::
ProgressFeatureBase::newStack(const NumEffectState& state)
{
  return new Stack(this, state);
}

int gpsshogi::
ProgressFeatureBase::pawnValue() const
{
  return test_eval_t::captureValue(newPtypeO(WHITE, PAWN))/2;
}

int gpsshogi::
ProgressFeatureBase::progress(const NumEffectState& state) const
{
  int progress = 0;
  for (size_t i=0; i<all.size(); ++i) {
    const int value = all[i].eval(state);
    progress += value;
  }
  return progress;
}

int gpsshogi::
ProgressFeatureBase::eval(const NumEffectState& state) const
{
  test_eval_t eval(state);
  int progress = 0;
  for (size_t i=0; i<all.size(); ++i) {
    const int value = all[i].eval(state);
    progress += value;
  }
  return compose(progress, maxProgress(),
		 eval.progressIndependentValue(),
		 eval.openingValue(),
		 eval.midgameValue(),
		 eval.endgameValue());
}

bool gpsshogi::
ProgressFeatureBase::load(const char *filename)
{
  boost::scoped_array<double> values(new double[dimension()]);
  std::ifstream is(filename);
  for (size_t i=0; i<dimension(); ++i)
    is >> values[i];
  setWeight(&values[0]);
  return is;
}

void gpsshogi::
ProgressFeatureBase::save(const char *filename) const
{
  std::ofstream os(filename);
  for (size_t i=0; i<all.size(); ++i) {
    for (size_t j=0; j<all[i].dimension(); ++j)
      os << all[i].value(j) << std::endl;
  }
  os << max_progress << std::endl;

  std::string f = filename;
  std::cerr << f << " " << f.find(".txt") << " " << f.substr(0, f.find(".txt")) + "-info.txt" << std::endl;
  
  if (f.find(".txt") != f.npos) {
    f = f.substr(0, f.find(".txt")) + "-info.txt";
    std::ofstream os(f.c_str());

    const time_t now = time(0);
    char ctime_buf[64];
    os << "# generated " << ctime_r(&now, ctime_buf);
    os << "#* all" << std::endl;
    for (size_t i=0; i<all.size(); ++i) 
      os << all[i].name() << " " << all[i].dimension() << std::endl;
    os << "MaxProgress 1" << std::endl;
  }
}

void gpsshogi::
ProgressFeatureBase::setWeight(const double *w)
{
  double scale = 0.0;
  for (size_t i=0; i<dimension(); ++i)
    scale += std::abs(w[i]);
  scale = meanAbsProgress()/scale*dimension();
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    all[i].setWeightScale(&w[0]+dim, scale);
    dim += all[i].dimension();
  }
  max_progress = round(w[dimension()-1]*scale);
}

void gpsshogi::
ProgressFeatureBase::saveWeight(double *w) const
{
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    all[i].saveWeight(&w[0]+dim);
    dim += all[i].dimension();
  }
}

void gpsshogi::
ProgressFeatureBase::features(const NumEffectState& state, double& value,
			   vector<std::pair<int, double> >& out,
			   int offset) const
{
  test_eval_t eval(state);
#ifndef L1BALL_NO_SORT
  const size_t org_size = out.size();  
#endif
  int dim = 0, progress = 0;
  for (size_t i=0; i<all.size(); ++i) {
    double his_value = 0.0;
    all[i].features(state, his_value, out, offset+dim);
    progress += his_value;
    dim += all[i].dimension();
  }
  const int max = maxProgress();
  if (progress <= 0 || progress >= max) {
    out.clear();
    if (progress <= 0)
      out.push_back(std::make_pair(dimension()-1, eval.openingValue()+eval.progressIndependentValue()));
    else
      out.push_back(std::make_pair(dimension()-1, eval.endgameValue()+eval.progressIndependentValue()));
  } else {
    const int c = max/2;
    if (progress == c) {
      out.clear();
      out.push_back(std::make_pair(dimension()-1, eval.midgameValue()+eval.progressIndependentValue()));
    } else if (progress < c) {
      const double scale = eval.midgameValue() - eval.openingValue();
      for (size_t i = 0; i < out.size(); ++i)
	out[i].second *= 2*scale;
      out.push_back(std::make_pair(dimension()-1, eval.openingValue()+eval.progressIndependentValue()));
    } else {
      assert(c < progress && c < max);
      const double scale = eval.endgameValue() - eval.midgameValue();
      for (size_t i = 0; i < out.size(); ++i)
	out[i].second *= 2*scale;
      out.push_back(std::make_pair(dimension()-1, eval.midgameValue()*2 - eval.endgameValue() +eval.progressIndependentValue()));      
    }
  }
  value = compose(progress, max, 
		  eval.progressIndependentValue(),
		  eval.openingValue(),
		  eval.midgameValue(),
		  eval.endgameValue());
#ifndef L1BALL_NO_SORT
  std::sort(out.begin()+org_size, out.end()); // todo: sort output of each feature
#endif
}

void gpsshogi::
ProgressFeatureBase::showSummary(std::ostream& os) const
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].showSummary(os);
  os << "max_progress " << max_progress << "\n";
}

void gpsshogi::
ProgressFeatureBase::showAll(std::ostream& os) const
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].showAll(os);
  os << "max_progress " << max_progress << "\n";
}

void gpsshogi::
ProgressFeatureBase::setRandom()
{
  for (size_t i=0; i<all.size(); ++i)
    all[i].setRandom();
}

/* ------------------------------------------------------------------------- */

gpsshogi::NullProgressFeatureEval::NullProgressFeatureEval()
{
  addFinished();
}

gpsshogi::NullProgressFeatureEval::~NullProgressFeatureEval()
{
}

double gpsshogi::NullProgressFeatureEval::meanAbsProgress() const
{
  return 1.0;
}

/* ------------------------------------------------------------------------- */

#if (defined LEARN_TEST_PROGRESS)
struct gpsshogi::HandProgressFeatureEval::HandProgress : public EvalComponent
{
  HandProgress() : EvalComponent(16)
  {
    for (int i=0; i<16; ++i)
      values[i] = i; // 1;
  }
  int eval(const osl::state::NumEffectState& state) const
  {
    return values[progress::Effect5x3(state).progress16().value()];
  }
  void features(const osl::state::NumEffectState& state, double& value, osl::stl::vector<std::pair<int, double> >& out, int offset) const
  {
    const int progress = progress::Effect5x3(state).progress16().value();
    out.push_back(std::make_pair(progress+offset, 1.0));
    value = values[progress];
  }
  const std::string name() const
  {
    return "HandProgress";
  }
  void showSummary(std::ostream& os) const
  {
    os << name();
    for (int i=0; i<16; ++i)
      os << ' ' << values[i];
    os << "\n";
  }
};

gpsshogi::HandProgressFeatureEval::HandProgressFeatureEval()
{
  all.push_back(new HandProgress());
  addFinished();
}

gpsshogi::HandProgressFeatureEval::~HandProgressFeatureEval()
{
}

double gpsshogi::HandProgressFeatureEval::meanAbsProgress() const
{
  return 8.0;
}
#endif


namespace gpsshogi
{
  using namespace osl;

  class ProgressPieceStand : public EvalComponent
  {
  public:
    ProgressPieceStand() : EvalComponent(osl::Piece::SIZE) {
      for (size_t i = 0; i < dimension(); ++i)
	values[i] = 1;
    }
    int eval(const osl::state::NumEffectState &state) const;
    int evalWithUpdate(const osl::state::NumEffectState &state,
		       osl::Move moved, int last_value) const;
    void features(const osl::state::NumEffectState &state, double& value,
		  osl::stl::vector<std::pair<int, double> >&diffs,
		  int offset) const;
    void showSummary(std::ostream &os) const;
    const std::string name() const { return "ProgressPieceStand"; };
  };

  class Effect5x3 : public EvalComponent
  {
    template <osl::Player P>
    static void effect5x3X(const osl::state::NumEffectState &state,
			   osl::misc::CArray<int, 5> &result)
    {
      const Position king = state.getKingPosition<P>();
      const Position center = Centering5x3::adjustCenter(king);
      const int min_x = center.x() - 2;
      const int min_y = center.y() - 1;

      for (int dx=0; dx<5; ++dx)
      {
	for (int dy=0; dy<3; ++dy)
	{
	  const Position target(min_x+dx,min_y+dy);
	  result[std::abs(target.x() - king.x())] +=
	    state.countEffect(PlayerTraits<P>::opponent, target);
	}
      }
    }
  public:
    Effect5x3() : EvalComponent(5)
    {
      for (size_t i = 0; i < dimension(); ++i)
	values[i] = 2;
    }
    int eval(const osl::state::NumEffectState& state) const
    {
      CArray<int, 5> count;
      count.fill(0);
      effect5x3X<BLACK>(state, count);
      effect5x3X<WHITE>(state, count);
      int result = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	result += value(i) * count[i];
      }
      return result;
    }
    void features(const osl::state::NumEffectState& state, double& value, osl::stl::vector<std::pair<int, double> >& out, int offset) const
    {
      CArray<int, 5> count;
      count.fill(0);
      effect5x3X<BLACK>(state, count);
      effect5x3X<WHITE>(state, count);
      value = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	if (count[i] != 0)
	{
	  value += this->value(i) * count[i];
	  out.push_back(std::make_pair(offset + i, count[i]));
	}
      }
    }
    const std::string name() const
    {
      return "Effect5x3";
    }
    void showSummary(std::ostream& os) const
    {
      os << name();
      for (size_t i = 0; i < dimension(); ++i)
      {
	os << " " << value(i);
      }
      os << std::endl;;
    }
  };

  template <bool Attack>
  class Effect5x3XY : public EvalComponent
  {
    template <Player P>
    static int index(Position king, Position target)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return x_diff * 5 + y_diff;
    }

    template <osl::Player P>
    static void effect5x3(const osl::state::NumEffectState &state,
			  osl::misc::CArray<int, 25> &result)
    {
      const Position king = state.getKingPosition<P>();
      const Player effect_player = (Attack ? PlayerTraits<P>::opponent : P);
      const Position center = Centering5x3::adjustCenter(king);
      const int min_x = center.x() - 2;
      const int min_y = center.y() - 1;

      for (int dx=0; dx<5; ++dx)
      {
	for (int dy=0; dy<3; ++dy)
	{
	  const Position target(min_x+dx,min_y+dy);
	  result[index<P>(king, target)] +=
	    state.countEffect(effect_player, target);
	}
      }
    }
  public:
    Effect5x3XY() : EvalComponent(25)
    {
      for (size_t i = 0; i < dimension(); ++i)
	values[i] = 2;
    }
    int eval(const osl::state::NumEffectState& state) const
    {
      CArray<int, 25> count;
      count.fill(0);
      effect5x3<BLACK>(state, count);
      effect5x3<WHITE>(state, count);
      int result = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	result += value(i) * count[i];
      }
      return result;
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      CArray<int, 25> count;
      count.fill(0);
      effect5x3<BLACK>(state, count);
      effect5x3<WHITE>(state, count);
      value = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	if (count[i] != 0)
	{
	  value += this->value(i) * count[i];
	  out.push_back(std::make_pair(offset + i, count[i]));
	}
      }
    }
    const std::string name() const
    {
      return Attack ? "Effect5x3XY" : "Effect5x3D";
    }
    void showSummary(std::ostream& os) const
    {
      os << name();
      for (size_t i = 0; i < dimension(); ++i)
      {
	os << " " << value(i);
      }
      os << std::endl;;
    }
  };

  class Effect5x3KY : public EvalComponent
  {
    template <Player P>
    static int index(Position king, Position target)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      const int king_y = (P == BLACK ? king.y() : 10 - king.y()); // [1, 9]
      return (x_diff * 5 + y_diff) * 9 + king_y - 1;
    }

    template <osl::Player P>
    static void effect5x3(const osl::state::NumEffectState &state,
			  osl::misc::CArray<int, 225> &result)
    {
      const Position king = state.getKingPosition<P>();
      const Position center = Centering5x3::adjustCenter(king);
      const int min_x = center.x() - 2;
      const int min_y = center.y() - 1;

      for (int dx=0; dx<5; ++dx)
      {
	for (int dy=0; dy<3; ++dy)
	{
	  const Position target(min_x+dx,min_y+dy);
	  result[index<P>(king, target)] +=
	    state.countEffect(PlayerTraits<P>::opponent, target);
	}
      }
    }
  public:
    Effect5x3KY() : EvalComponent(225)
    {
      for (size_t i = 0; i < dimension(); ++i)
	values[i] = 2;
    }
    int eval(const osl::state::NumEffectState& state) const
    {
      CArray<int, 225> count;
      count.fill(0);
      effect5x3<BLACK>(state, count);
      effect5x3<WHITE>(state, count);
      int result = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	result += value(i) * count[i];
      }
      return result;
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      CArray<int, 225> count;
      count.fill(0);
      effect5x3<BLACK>(state, count);
      effect5x3<WHITE>(state, count);
      value = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	if (count[i] != 0)
	{
	  value += this->value(i) * count[i];
	  out.push_back(std::make_pair(offset + i, count[i]));
	}
      }
    }
    const std::string name() const
    {
      return "Effect5x3KY";
    }
    void showSummary(std::ostream& os) const
    {
      os << name();
      for (int king_y = 0; king_y < 9; ++king_y)
      {
	os << "Y: " << king_y << std::endl;
	for (int x = 0; x < 5; ++x)
	{
	  for (int y = 0; y < 5; ++y)
	  {
	    os << value((x * 5 + y) * 9 + king_y) << " ";
	  }
	  os << std::endl;
	}
      }
    }
  };

  class Effect5x3KX : public EvalComponent
  {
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

    template <osl::Player P>
    static void effect5x3(const osl::state::NumEffectState &state,
			  osl::misc::CArray<int, 225> &result)
    {
      const Position king = state.getKingPosition<P>();
      const Position center = Centering5x3::adjustCenter(king);
      const int min_x = center.x() - 2;
      const int min_y = center.y() - 1;

      for (int dx=0; dx<5; ++dx)
      {
	for (int dy=0; dy<3; ++dy)
	{
	  const Position target(min_x+dx,min_y+dy);
	  result[index<P>(king, target)] +=
	    state.countEffect(PlayerTraits<P>::opponent, target);
	}
      }
    }
  public:
    Effect5x3KX() : EvalComponent(225)
    {
      for (size_t i = 0; i < dimension(); ++i)
	values[i] = 2;
    }
    int eval(const osl::state::NumEffectState& state) const
    {
      CArray<int, 225> count;
      count.fill(0);
      effect5x3<BLACK>(state, count);
      effect5x3<WHITE>(state, count);
      int result = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	result += value(i) * count[i];
      }
      return result;
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      CArray<int, 225> count;
      count.fill(0);
      effect5x3<BLACK>(state, count);
      effect5x3<WHITE>(state, count);
      value = 0;
      for (size_t i = 0; i < count.size(); ++i)
      {
	if (count[i] != 0)
	{
	  value += this->value(i) * count[i];
	  out.push_back(std::make_pair(offset + i, count[i]));
	}
      }
    }
    const std::string name() const
    {
      return "Effect5x3KX";
    }
  };

  template <bool Attack>
  class Effect5x3PerEffect : public EvalComponent
  {
    template <Player P>
    static int index(Position king, Position target,
		     int count)
    {
      const int x_diff = std::abs(king.x() - target.x()); // [0, 4]
      const int y_diff = (P == BLACK ? king.y() - target.y() :
			  target.y() - king.y()) + 2; // [-2, 2] + 2
      return x_diff * 5 + y_diff + std::min(8, count) * 25;
    }

    template <osl::Player P, class Cache>
    static void effect5x3(const osl::state::NumEffectState &state,
			  Cache &result)
    {
      const Position king = state.getKingPosition<P>();
      const Player effect_player = (Attack ? PlayerTraits<P>::opponent : P);
      const Position center = Centering5x3::adjustCenter(king);
      const int min_x = center.x() - 2;
      const int min_y = center.y() - 1;

      for (int dx=0; dx<5; ++dx)
      {
	for (int dy=0; dy<3; ++dy)
	{
	  const Position target(min_x+dx,min_y+dy);
	  result.add(index<P>(king, target,
			      state.countEffect(effect_player, target)), 1);
	}
      }
    }
  public:
    Effect5x3PerEffect() : EvalComponent(25 * 9)
    {
      for (size_t i = 0; i < dimension(); ++i)
	values[i] = 2;
    }
    int eval(const osl::state::NumEffectState& state) const
    {
      IndexCacheI<30> features;
      effect5x3<BLACK>(state, features);
      effect5x3<WHITE>(state, features);
      int result = 0;
      for (size_t i = 0; i < features.size(); ++i)
      {
	result += value(features[i].first) * features[i].second;
      }
      return result;
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      IndexCache<30> feature_value;
      effect5x3<BLACK>(state, feature_value);
      effect5x3<WHITE>(state, feature_value);
      size_t start = out.size();
      feature_value.uniqWrite(out, offset);
      value = 0.0;
      for (size_t i = start; i < out.size(); ++i)
      {
	value += this->value(out[i].first - offset) * out[i].second;
      }
    }
    const std::string name() const
    {
      return Attack ? "Effect5x3PerEffect" : "Effect5x3PerEffectD";
    }
  };

  template <bool Attack>
  class Effect5x3PerEffectY : public EvalComponent
  {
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

    template <osl::Player P, class Cache>
    static void effect5x3(const osl::state::NumEffectState &state,
			  Cache &result)
    {
      const Position king = state.getKingPosition<P>();
      const Player effect_player = (Attack ? PlayerTraits<P>::opponent : P);
      const Position center = Centering5x3::adjustCenter(king);
      const int min_x = center.x() - 2;
      const int min_y = center.y() - 1;

      for (int dx=0; dx<5; ++dx)
      {
	for (int dy=0; dy<3; ++dy)
	{
	  const Position target(min_x+dx,min_y+dy);
	  result.add(index<P>(king, target,
			      state.countEffect(effect_player, target)), 1);
	}
      }
    }
  public:
    Effect5x3PerEffectY() : EvalComponent(25 * 9 * 9)
    {
      for (size_t i = 0; i < dimension(); ++i)
	values[i] = 2;
    }
    int eval(const osl::state::NumEffectState& state) const
    {
      IndexCacheI<30> features;
      effect5x3<BLACK>(state, features);
      effect5x3<WHITE>(state, features);
      int result = 0;
      for (size_t i = 0; i < features.size(); ++i)
      {
	result += value(features[i].first) * features[i].second;
      }
      return result;
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      IndexCache<30> feature_value;
      effect5x3<BLACK>(state, feature_value);
      effect5x3<WHITE>(state, feature_value);
      size_t start = out.size();
      feature_value.uniqWrite(out, offset);
      value = 0.0;
      for (size_t i = start; i < out.size(); ++i)
      {
	value += this->value(out[i].first - offset) * out[i].second;
      }
    }
    const std::string name() const
    {
      return Attack ? "Effect5x3PerEffectY" : "Effect5x3PerEffectYD";
    }
  };

  class AttackPieces5x5 : public EvalComponent
  {
    void effectPieces(
      const osl::state::NumEffectState &state,
      const osl::Player player,
      int &rook, int &bishop, int &gold, int &silver,
      int &promoted) const
    {
      const Position king = state.getKingPosition(alt(player));
      const int min_x = std::max(1, king.x() - 2);
      const int max_x = std::min(9, king.x() + 2);
      const int min_y = std::max(1, king.y() - 2);
      const int max_y = std::min(9, king.y() + 2);

      PieceMask mask;
      for (int y = min_y; y <= max_y; ++y)
      {
	for (int x = min_x; x <= max_x; ++x)
	{
	  const Position target(x, y);
	  mask = mask | state.getEffect(target);
	}
      }
      mask = mask & state.getOnBoardMask(player);

      rook = mask.selectBit<ROOK>().countBit();
      bishop = mask.selectBit<BISHOP>().countBit();
      gold = mask.selectBit<GOLD>().countBit();
      silver = mask.selectBit<SILVER>().countBit();
      PieceMask promoted_pieces = mask & state.promotedPieces();
      promoted_pieces.clearBit<ROOK>();
      promoted_pieces.clearBit<BISHOP>();
      promoted = std::min(promoted_pieces.countBit(), 4);
    }
    int index(int rook, int bishop, int gold, int silver, int promoted) const
    {
      assert(0 <= promoted && promoted <= 4);
      return promoted + 5 * (silver + 5 * (gold + 5 * (bishop + 3 * rook)));
    }
  public:
    // rook, bishop, gold, silver, promoted (up to 4)
    AttackPieces5x5() : EvalComponent(3 * 3 * 5 * 5 * 5) { }
    int eval(const osl::state::NumEffectState& state) const
    {
      int rook, bishop, gold, silver, promoted;
      effectPieces(state, BLACK, rook, bishop, gold, silver, promoted);
      const int black_index =
	index(rook + state.countPiecesOnStand<ROOK>(BLACK),
	      bishop + state.countPiecesOnStand<BISHOP>(BLACK),
	      gold + state.countPiecesOnStand<GOLD>(BLACK),
	      silver + state.countPiecesOnStand<SILVER>(BLACK),
	      promoted);
      effectPieces(state, WHITE, rook, bishop, gold, silver, promoted);
      const int white_index =
	index(rook + state.countPiecesOnStand<ROOK>(WHITE),
	      bishop + state.countPiecesOnStand<BISHOP>(WHITE),
	      gold + state.countPiecesOnStand<GOLD>(WHITE),
	      silver + state.countPiecesOnStand<SILVER>(WHITE),
	      promoted);
      return value(black_index) + value(white_index);
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      value = 0.0;
      int rook, bishop, gold, silver, promoted;
      effectPieces(state, BLACK, rook, bishop, gold, silver, promoted);
      const int black_index =
	index(rook + state.countPiecesOnStand<ROOK>(BLACK),
	      bishop + state.countPiecesOnStand<BISHOP>(BLACK),
	      gold + state.countPiecesOnStand<GOLD>(BLACK),
	      silver + state.countPiecesOnStand<SILVER>(BLACK),
	      promoted);
      effectPieces(state, WHITE, rook, bishop, gold, silver, promoted);
      out.push_back(std::make_pair(offset + black_index, 1));
      value += this->value(black_index);
      const int white_index =
	index(rook + state.countPiecesOnStand<ROOK>(WHITE),
	      bishop + state.countPiecesOnStand<BISHOP>(WHITE),
	      gold + state.countPiecesOnStand<GOLD>(WHITE),
	      silver + state.countPiecesOnStand<SILVER>(WHITE),
	      promoted);
      out.push_back(std::make_pair(offset + white_index, 1));
      value += this->value(white_index);
    }
    const std::string name() const { return "AttackPieces5x5"; }
  };

  class AttackPieces5x5Y : public EvalComponent
  {
    void effectPieces(
      const osl::state::NumEffectState &state,
      const osl::Player player,
      int &rook, int &bishop, int &gold, int &silver,
      int &promoted) const
    {
      const Position king = state.getKingPosition(alt(player));
      const int min_x = std::max(1, king.x() - 2);
      const int max_x = std::min(9, king.x() + 2);
      const int min_y = std::max(1, king.y() - 2);
      const int max_y = std::min(9, king.y() + 2);

      PieceMask mask;
      for (int y = min_y; y <= max_y; ++y)
      {
	for (int x = min_x; x <= max_x; ++x)
	{
	  const Position target(x, y);
	  mask = mask | state.getEffect(target);
	}
      }
      mask = mask & state.getOnBoardMask(player);

      rook = mask.selectBit<ROOK>().countBit();
      bishop = mask.selectBit<BISHOP>().countBit();
      gold = mask.selectBit<GOLD>().countBit();
      silver = mask.selectBit<SILVER>().countBit();
      PieceMask promoted_pieces = mask & state.promotedPieces();
      promoted_pieces.clearBit<ROOK>();
      promoted_pieces.clearBit<BISHOP>();
      promoted = std::min(promoted_pieces.countBit(), 4);
    }
    int index(int rook, int bishop, int gold, int silver, int promoted,
	      int king_y) const
    {
      assert(0 <= promoted && promoted <= 4);
      return king_y - 1 +
	9 * (promoted + 5 * (silver + 5 * (gold + 5 * (bishop + 3 * rook))));
    }
  public:
    // rook, bishop, gold, silver, promoted (up to 4), king_y
    AttackPieces5x5Y() : EvalComponent(3 * 3 * 5 * 5 * 5 * 9) { }
    int eval(const osl::state::NumEffectState& state) const
    {
      int rook, bishop, gold, silver, promoted;
      effectPieces(state, BLACK, rook, bishop, gold, silver, promoted);
      const int black_index =
	index(rook + state.countPiecesOnStand<ROOK>(BLACK),
	      bishop + state.countPiecesOnStand<BISHOP>(BLACK),
	      gold + state.countPiecesOnStand<GOLD>(BLACK),
	      silver + state.countPiecesOnStand<SILVER>(BLACK),
	      promoted,
	      10 - state.getKingPosition<WHITE>().y());
      effectPieces(state, WHITE, rook, bishop, gold, silver, promoted);
      const int white_index =
	index(rook + state.countPiecesOnStand<ROOK>(WHITE),
	      bishop + state.countPiecesOnStand<BISHOP>(WHITE),
	      gold + state.countPiecesOnStand<GOLD>(WHITE),
	      silver + state.countPiecesOnStand<SILVER>(WHITE),
	      promoted,
	      state.getKingPosition<BLACK>().y());
      return value(black_index) + value(white_index);
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      value = 0.0;
      int rook, bishop, gold, silver, promoted;
      effectPieces(state, BLACK, rook, bishop, gold, silver, promoted);
      const int black_index =
	index(rook + state.countPiecesOnStand<ROOK>(BLACK),
	      bishop + state.countPiecesOnStand<BISHOP>(BLACK),
	      gold + state.countPiecesOnStand<GOLD>(BLACK),
	      silver + state.countPiecesOnStand<SILVER>(BLACK),
	      promoted,
	      10 - state.getKingPosition<WHITE>().y());
      effectPieces(state, WHITE, rook, bishop, gold, silver, promoted);
      out.push_back(std::make_pair(offset + black_index, 1));
      value += this->value(black_index);
      const int white_index =
	index(rook + state.countPiecesOnStand<ROOK>(WHITE),
	      bishop + state.countPiecesOnStand<BISHOP>(WHITE),
	      gold + state.countPiecesOnStand<GOLD>(WHITE),
	      silver + state.countPiecesOnStand<SILVER>(WHITE),
	      promoted,
	      state.getKingPosition<BLACK>().y());
      out.push_back(std::make_pair(offset + white_index, 1));
      value += this->value(white_index);
    }
    const std::string name() const { return "AttackPieces5x5Y"; }
  };

  class AttackPieces5x5X : public EvalComponent
  {
    void effectPieces(
      const osl::state::NumEffectState &state,
      const osl::Player player,
      int &rook, int &bishop, int &gold, int &silver,
      int &promoted) const
    {
      const Position king = state.getKingPosition(alt(player));
      const int min_x = std::max(1, king.x() - 2);
      const int max_x = std::min(9, king.x() + 2);
      const int min_y = std::max(1, king.y() - 2);
      const int max_y = std::min(9, king.y() + 2);

      PieceMask mask;
      for (int y = min_y; y <= max_y; ++y)
      {
	for (int x = min_x; x <= max_x; ++x)
	{
	  const Position target(x, y);
	  mask = mask | state.getEffect(target);
	}
      }
      mask = mask & state.getOnBoardMask(player);

      rook = mask.selectBit<ROOK>().countBit();
      bishop = mask.selectBit<BISHOP>().countBit();
      gold = mask.selectBit<GOLD>().countBit();
      silver = mask.selectBit<SILVER>().countBit();
      PieceMask promoted_pieces = mask & state.promotedPieces();
      promoted_pieces.clearBit<ROOK>();
      promoted_pieces.clearBit<BISHOP>();
      promoted = std::min(promoted_pieces.countBit(), 4);
    }
    int index(int rook, int bishop, int gold, int silver, int promoted,
	      int king_x) const
    {
      assert(0 <= promoted && promoted <= 4);
      if (king_x > 5)
	king_x = 10 - king_x;
      return king_x - 1 +
	5 * (promoted + 5 * (silver + 5 * (gold + 5 * (bishop + 3 * rook))));
    }
  public:
    // rook, bishop, gold, silver, promoted (up to 4), king_x
    AttackPieces5x5X() : EvalComponent(3 * 3 * 5 * 5 * 5 * 5) { }
    int eval(const osl::state::NumEffectState& state) const
    {
      int rook, bishop, gold, silver, promoted;
      effectPieces(state, BLACK, rook, bishop, gold, silver, promoted);
      const int black_index =
	index(rook + state.countPiecesOnStand<ROOK>(BLACK),
	      bishop + state.countPiecesOnStand<BISHOP>(BLACK),
	      gold + state.countPiecesOnStand<GOLD>(BLACK),
	      silver + state.countPiecesOnStand<SILVER>(BLACK),
	      promoted,
	      state.getKingPosition<WHITE>().x());
      effectPieces(state, WHITE, rook, bishop, gold, silver, promoted);
      const int white_index =
	index(rook + state.countPiecesOnStand<ROOK>(WHITE),
	      bishop + state.countPiecesOnStand<BISHOP>(WHITE),
	      gold + state.countPiecesOnStand<GOLD>(WHITE),
	      silver + state.countPiecesOnStand<SILVER>(WHITE),
	      promoted,
	      state.getKingPosition<BLACK>().x());
      return value(black_index) + value(white_index);
    }
    void features(const osl::state::NumEffectState& state,
		  double& value,
		  osl::stl::vector<std::pair<int, double> >& out,
		  int offset) const
    {
      value = 0.0;
      int rook, bishop, gold, silver, promoted;
      effectPieces(state, BLACK, rook, bishop, gold, silver, promoted);
      const int black_index =
	index(rook + state.countPiecesOnStand<ROOK>(BLACK),
	      bishop + state.countPiecesOnStand<BISHOP>(BLACK),
	      gold + state.countPiecesOnStand<GOLD>(BLACK),
	      silver + state.countPiecesOnStand<SILVER>(BLACK),
	      promoted,
	      state.getKingPosition<WHITE>().x());
      effectPieces(state, WHITE, rook, bishop, gold, silver, promoted);
      out.push_back(std::make_pair(offset + black_index, 1));
      value += this->value(black_index);
      const int white_index =
	index(rook + state.countPiecesOnStand<ROOK>(WHITE),
	      bishop + state.countPiecesOnStand<BISHOP>(WHITE),
	      gold + state.countPiecesOnStand<GOLD>(WHITE),
	      silver + state.countPiecesOnStand<SILVER>(WHITE),
	      promoted,
	      state.getKingPosition<BLACK>().x());
      out.push_back(std::make_pair(offset + white_index, 1));
      value += this->value(white_index);
    }
    const std::string name() const { return "AttackPieces5x5X"; }
  };
  class EffectState5x5 : public EvalComponent
  {
  private:
    template <Player Attack, class Cache>
    void feature(const NumEffectState &state,
		 Cache &features) const
    {
      const Position king =
	state.getKingPosition<PlayerTraits<Attack>::opponent>();
      const int min_x = std::max(1, king.x() - 2);
      const int max_x = std::min(9, king.x() + 2);
      const int min_y = std::max(1, king.y() - 2);
      const int max_y = std::min(9, king.y() + 2);

      for (int y = min_y; y <= max_y; ++y)
      {
	for (int x = min_x; x <= max_x; ++x)
	{
	  const Position target(x, y);
	  const NumBitmapEffect effect = state.getEffect(target);
	  const int effect_diff = effect.countEffect(Attack) -
	    effect.countEffect(PlayerTraits<Attack>::opponent);
	  const int x_diff = std::abs(x - king.x()); // [0, 2]
	  // [-2, 2]
	  const int y_diff = (Attack == BLACK ? king.y() - y : y - king.y());
	  int index = std::max(std::min(effect_diff, 2), -2) + 2 + 5 * x_diff +
	    5 * 3 * (y_diff + 2);
	  features.add(index, 1);
	}
      }
    }
  public:
    // 3 * 5 * 5 (x, y, effect)
    EffectState5x5() : EvalComponent(75) { }
    int eval(const NumEffectState &state) const
    {
      int result = 0;
      IndexCacheI<100> feature_value;
      feature<BLACK>(state, feature_value);
      feature<WHITE>(state, feature_value);
      for (size_t i = 0; i < feature_value.size(); ++i)
      {
	result += value(feature_value[i].first) * feature_value[i].second;
      }
      return result;
    }
    void features(const NumEffectState& state,
		  double& value,
		  vector<std::pair<int, double> >& out,
		  int offset) const
    {
      IndexCache<100> feature_value;
      feature<BLACK>(state, feature_value);
      feature<WHITE>(state, feature_value);
      size_t start = out.size();
      feature_value.uniqWrite(out, offset);
      value = 0.0;
      for (size_t i = start; i < out.size(); ++i)
      {
	value += this->value(out[i].first - offset) * out[i].second;
      }
    }
    const std::string name() const { return "EffectState5x5"; }
    void showSummary(std::ostream &os) const
    {
      for (int effect = 0; effect < 5; ++effect)
      {
	for (int y = 0; y < 5; ++y)
	{
	  for (int x = 0; x < 3; ++x)
	  {
	    os << value(effect + 5 * x + 5 * 3 * y) << " ";
	  }
	  os << std::endl;
	}
	os << std::endl;
      }
    }
  };
};

int gpsshogi::ProgressPieceStand::evalWithUpdate(
  const osl::state::NumEffectState &state, osl::Move moved,
  int last_value) const
{
  if (moved.isPass())
    return last_value;
  osl::Ptype captured = moved.capturePtype();
  if (moved.isDrop())
  {
    int count = state.countPiecesOnStand(moved.player(), moved.ptype()) + 1;
    return last_value -
      value(Ptype_Table.getIndexMin(moved.ptype()) + count - 1);
  }
  else if (captured != PTYPE_EMPTY)
  {
    Ptype ptype = unpromote(captured);
    int count = state.countPiecesOnStand(moved.player(), ptype);
    return last_value +
      value(Ptype_Table.getIndexMin(ptype) + count - 1) ;
  }
  else
    return last_value;
}

int gpsshogi::ProgressPieceStand::eval(
  const osl::state::NumEffectState &state) const
{
  int result = 0;
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    const Ptype ptype = osl::PieceStand::order[i];
    const int black_count =
      state.countPiecesOnStand(osl::BLACK, osl::PieceStand::order[i]);
    const int white_count =
      state.countPiecesOnStand(osl::WHITE, osl::PieceStand::order[i]);
    for (int j = 0; j < black_count; ++j)
    {
      result += value(Ptype_Table.getIndexMin(ptype) + j);
    }
    for (int j = 0; j < white_count; ++j)
    {
      result += value(Ptype_Table.getIndexMin(ptype) + j);
    }
  }
  return result;
}

void gpsshogi::ProgressPieceStand::features(
  const osl::state::NumEffectState &state, double& value,
  osl::stl::vector<std::pair<int, double> >&diffs,
  int offset) const
{
  value = 0.0;
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    const Ptype ptype = osl::PieceStand::order[i];
    const int black_count =
      state.countPiecesOnStand(osl::BLACK, osl::PieceStand::order[i]);
    const int white_count =
      state.countPiecesOnStand(osl::WHITE, osl::PieceStand::order[i]);
    const int max = std::max(black_count, white_count);
    const int min = std::min(black_count, white_count);
    for (int j = 0; j < min; ++j)
    {
      const int index = Ptype_Table.getIndexMin(ptype) + j;
      value += this->value(index) * 2;
      diffs.push_back(std::make_pair(offset + index, 2));
    }
    for (int j = min; j < max; ++j)
    {
      const int index = Ptype_Table.getIndexMin(ptype) + j;
      value += this->value(index) * 1;
      diffs.push_back(std::make_pair(offset + index, 1));
    }
  }
}

void gpsshogi::ProgressPieceStand::showSummary(std::ostream &os) const
{
  os << "Stand ";
  for (size_t i = 0; i < osl::PieceStand::order.size(); ++i)
  {
    Ptype ptype = osl::PieceStand::order[i];
    os << ptype << " ";
    for (int j = Ptype_Table.getIndexMin(ptype);
	 j < Ptype_Table.getIndexLimit(ptype);
	 ++j)
    {
      os << this->value(j) << " ";
    }
    os << std::endl;
  }
}

#if (defined LEARN_TEST_PROGRESS)
gpsshogi::EffectProgressFeatureEval::EffectProgressFeatureEval()
{
  all.push_back(new Effect5x3XY<true>);
  all.push_back(new Effect5x3KX);
  all.push_back(new Effect5x3KY);
  all.push_back(new ProgressPieceStand);
  all.push_back(new AttackPieces5x5);
  all.push_back(new EffectState5x5);
  all.push_back(new Effect5x3XY<false>);
  all.push_back(new Effect5x3PerEffect<true>);
  all.push_back(new AttackPieces5x5X);
  all.push_back(new AttackPieces5x5Y);
  all.push_back(new Effect5x3PerEffect<false>);
  all.push_back(new Effect5x3PerEffectY<true>);
  addFinished();
}

double gpsshogi::EffectProgressFeatureEval::meanAbsProgress() const
{
  return 1.0;
}
#endif
gpsshogi::StableEffectProgressFeatureEval::StableEffectProgressFeatureEval()
{
  all.push_back(new Effect5x3XY<true>);
  all.push_back(new Effect5x3KX);
  all.push_back(new Effect5x3KY);
  all.push_back(new ProgressPieceStand);
  all.push_back(new AttackPieces5x5);
  all.push_back(new EffectState5x5);
  all.push_back(new Effect5x3XY<false>);
  all.push_back(new Effect5x3PerEffect<true>);
  all.push_back(new AttackPieces5x5X);
  all.push_back(new AttackPieces5x5Y);
  all.push_back(new Effect5x3PerEffect<false>);
  all.push_back(new Effect5x3PerEffectY<true>);
  addFinished();
}

double gpsshogi::StableEffectProgressFeatureEval::meanAbsProgress() const
{
  return 1.0;
}

void gpsshogi::
StableEffectProgressFeatureEval::setWeight(const double *w)
{
  int dim = 0;
  for (size_t i=0; i<all.size(); ++i) {
    all[i].setWeightScale(&w[0]+dim, 1.0);
    dim += all[i].dimension();
  }
  max_progress = w[dimension()-1];
#ifdef EVAL_QUAD
  while (((max_progress/4) % 3) && max_progress > 0)
    --max_progress;
#endif
}

/* ------------------------------------------------------------------------- */

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
