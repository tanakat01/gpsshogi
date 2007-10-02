/* rating.cc
 */
// http://remi.coulom.free.fr/Amsterdam2007/

#include "osl/checkmate/immediateCheckmate.h"
#include "osl/eval/pieceEval.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/state/numEffectState.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/move_classifier/check_.h"
#include "osl/move_classifier/moveAdaptor.h"
#include "osl/record/kisen.h"
#include "osl/apply_move/applyMove.h"
#include "osl/container/moveVector.h"
#include "osl/container/moveStack.h"
#include "osl/container/moveLogProbVector.h"

#include <boost/thread/thread.hpp>
#include <boost/ptr_container/ptr_vector.hpp>
#include <boost/program_options.hpp>
#include <algorithm>
#include <valarray>
#include <string>
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace osl;

namespace po = boost::program_options;
typedef std::valarray<double> valarray_t;
typedef std::pair<int,int> range_t;

void analyze();

size_t num_records;
std::string kisen_filename;
int verbose;
std::string output_filename, input_filename;
bool verify;
size_t num_cpus;

int main(int argc, char **argv)
{
  po::options_description options("all_options");
  options.add_options()
    ("num-records,n",
     po::value<size_t>(&num_records)->default_value(100),
     "number of records to be analyzed (all if 0)")
    ("kisen-file,k",
     po::value<std::string>(&kisen_filename)->default_value("../../data/kisen/01.kif"),
     "filename for records to be analyzed")
    ("output,o",
     po::value<std::string>(&output_filename)->default_value("rating.txt"),
     "filename for store rating conputed")
    ("load,l",
     po::value<std::string>(&input_filename)->default_value("rating.txt"),
     "filename for initial rating")
    ("num-cpus,N",
     po::value<size_t>(&num_cpus)->default_value(1),
     "number cpus to be used")
    ("verify",
     po::value<bool>(&verify)->default_value(false),
     "verify instead of learn")
    ("verbose,v",
     po::value<int>(&verbose)->default_value(1),
     "verboseness")
    ("help", "produce help message")
    ;

  po::variables_map vm;
  try {
    po::store(po::parse_command_line(argc, argv, options), vm);
    po::notify(vm);
  }
  catch (std::exception& e) {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << options << std::endl;
    return 1;
  }
  if (vm.count("help")) {
    std::cerr << options << std::endl;
    return 0;
  }
  analyze();
}

class Feature
{
  std::string my_name;
public:
  Feature(const std::string& name) : my_name(name)
  {
  }
  virtual ~Feature();
  virtual bool match(const NumEffectState& state, Move, const MoveStack&) const =0;
  const std::string& name() const { return my_name; }
};

Feature::~Feature()
{
}


class TakeBack : public Feature
{
public:
  TakeBack() : Feature("TakeBack")
  {
  }
  bool match(const NumEffectState&, Move move, const MoveStack& history) const
  {
    return move.to() == history.lastMove().to();
  }
};

class TakeBack2 : public Feature
{
public:
  TakeBack2() : Feature("TakeBack2")
  {
  }
  bool match(const NumEffectState&, Move move, const MoveStack& history) const
  {
    return history.hasLastMove(2)
      && move.to() == history.lastMove().to()
      && move.to() == history.lastMove(2).to();
  }
};

class Capture : public Feature
{
  int first, last;
  static const std::string name(int first, int last) 
  {
    std::ostringstream os;
    os << "Cap(";
    if (first == -999999)
      os << "-inf";
    else
      os << first;
    os << ",";
    if (last == 999999)
      os << "inf";
    else
      os << last;
    os << ")";
    return os.str();
  }
public:
  Capture(int f, int l) : Feature(name(f, l)), first(f), last(l) {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    int see = PieceEval::computeDiffAfterMoveForRP(state, move);
    see = see*100/128;
    return first <= see && see < last;
  }
};

class DirectCheck : public Feature
{
public:
  DirectCheck() : Feature("DirectCheck") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    using namespace osl::move_classifier;
    return PlayerMoveAdaptor<osl::move_classifier::DirectCheck>::isMember(state, move);
  }
};
class OpenCheck : public Feature
{
public:
  OpenCheck() : Feature("OpenCheck") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    using namespace osl::move_classifier;
    return ConditionAdaptor<osl::move_classifier::OpenCheck>::isMember(state, move);
  }
};

class Attacked : public Feature
{
public:
  Attacked() : Feature("Attacked") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    return ! move.isDrop() && state.hasEffectBy(alt(move.player()), move.from());
  }
};

class Supported : public Feature
{
public:
  Supported() : Feature("Supported") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    return ! move.isDrop() && state.hasEffectBy(move.player(), move.from());
  }
};

class ToSupported : public Feature
{
public:
  ToSupported() : Feature("ToSupported") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    return state.hasEffectBy(move.player(), move.to());
  }
};

class Block : public Feature
{
public:
  Block() : Feature("Block") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    return state.hasEffectByPtype<LANCE>(alt(move.player()), move.to())
      || state.hasEffectByPtype<BISHOP>(alt(move.player()), move.to())
      || state.hasEffectByPtype<ROOK>(alt(move.player()), move.to());
  }
};

class Open : public Feature
{
public:
  Open() : Feature("Open") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    if (move.isDrop())
      return false;
    return state.hasEffectByPtype<LANCE>(move.player(), move.from())
      || state.hasEffectByPtype<BISHOP>(move.player(), move.from())
      || state.hasEffectByPtype<ROOK>(move.player(), move.from());
  }
};

class Drop : public Feature
{
public:
  Drop() : Feature("Drop") {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    return move.isDrop();
  }
};

class ContinueCapture : public Feature
{
public:
  ContinueCapture() : Feature("Cont.Capture") {}
  bool match(const NumEffectState& state, Move move, const MoveStack& history) const
  {
    return history.hasLastMove(2) && history.lastMove(2).to() == move.from();
  }
};

class Soppo : public Feature
{
  int first, last;
public:
  static const std::string name(int first, int last) 
  {
    std::ostringstream os;
    os << "Soppo(" << first << "," << last << ")";
    return os.str();
  }
  Soppo(int f, int l) : Feature(name(f,l)), first(f), last(l) {}
  static int distance(Position l, Position r) 
  {
    return abs(l.x() - r.x()) + abs(l.y() - r.y());
  }
  static int distance(const NumEffectState& state, Position to) 
  {
    const Position black = state.getKingPosition(BLACK);
    const Position white = state.getKingPosition(WHITE);
    return std::min(distance(black, to), distance(white, to));
  }
  bool match(const NumEffectState& state, Move move, const MoveStack& history) const
  {
    int distance = this->distance(state, move.to());
    return first <= distance && distance < last;
  }
};

class Tataki : public Feature
{
public:
  Tataki() : Feature("Tataki") {}
  bool match(const NumEffectState& state, Move move, const MoveStack& history) const
  {
    if (move.ptype() != PAWN)
      return false;
    const Player player = move.player();
    const Position front = Board_Table.nextPosition(player, move.to() ,U);
    return state.getPieceAt(front).isOnBoardByOwner(alt(player))
      && ! state.hasEffectBy(player, move.to());
  }
};

class PawnAttack : public Feature
{
public:
  PawnAttack() : Feature("PawnAttack") {}
  bool match(const NumEffectState& state, Move move, const MoveStack& history) const
  {
    if (move.ptype() != PAWN)
      return false;
    const Player player = move.player();
    const Position front = Board_Table.nextPosition(player, move.to() ,U);
    return state.getPieceAt(front).isOnBoardByOwner(alt(player))
      && state.hasEffectBy(player, move.to());
  }
};

class PositionX : public Feature
{
  int x;
  static const std::string name(int x) 
  {
    std::ostringstream os;
    os << "PX" << x;
    return os.str();
  }
public:
  PositionX(int ix) : Feature(name(ix)), x(ix) {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    int mx = move.to().x();
    if (mx > 5)
      mx = 10-mx;
    return x == mx;
  }
};

class PositionY : public Feature
{
  int y;
  static const std::string name(int y) 
  {
    std::ostringstream os;
    os << "PY" << y;
    return os.str();
  }
public:
  PositionY(int iy) : Feature(name(iy)), y(iy) {}
  bool match(const NumEffectState& state, Move move, const MoveStack&) const
  {
    int my = move.to().y();
    if (move.player() == WHITE)
      my = 10 - my;
    if (move.ptype() == KNIGHT || move.ptype() == LANCE)
      --my;
    return y == my;
  }
};

/** independent set of features */
struct Group : public boost::ptr_vector<Feature> 
{
  Group() {}
  Group(Feature *f) { push_back(f); }
  virtual ~Group();
  virtual void show(std::ostream&, int name_width, const range_t& range, 
		    const vector<double>& weights) const;
  void showMinMax(std::ostream& os, int name_width, const range_t& range, 
		  const vector<double>& weights, const char *name) const;
  void showAll(std::ostream& os, int name_width, const range_t& range, 
	       const vector<double>& weights, const char *name) const
  {
    showMinMax(os, name_width, range, weights, name);
    for (size_t i=0; i<size(); ++i) {
      os << " " << (*this)[i].name() << " " << 400*log10(weights[i+range.first]);
    }
    os << "\n";
  }
};

Group::~Group()
{
}

void Group::show(std::ostream& os, int name_width, const range_t& range, 
		 const vector<double>& weights) const
{
  for (size_t f=0; f<size(); ++f) {
    os << std::setw(name_width) 
       << (*this)[f].name() 
       << "  " << 400*log10(weights[f+range.first]) << "\n";
  }
}

void Group::showMinMax(std::ostream& os, int name_width, const range_t& range, 
		       const vector<double>& weights, const char *name) const 
{
  double min = 10000000000, max = -10000000000;
    for (size_t i=0; i<size(); ++i) {
      min = std::min(min, 400*log10(weights[i+range.first]));
      max = std::max(max, 400*log10(weights[i+range.first]));
    }
    os << std::setw(name_width) 
       << name
       << "  [" << min << " -- " << max << "] ";
}

struct CaptureGroup : public Group
{
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
  CaptureGroup()
  {
    push_back(new Capture(1001,999999));
    push_back(new Capture(601,1001));
    push_back(new Capture(201,601));
    push_back(new Capture(1,201));
    push_back(new Capture(0,1));
    push_back(new Capture(-400,0));
    push_back(new Capture(-800,-400));
    push_back(new Capture(-999999,-800));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights, "Capture");
  }
};

struct SoppoGroup : public Group
{
  SoppoGroup()
  {
    push_back(new Soppo(2,6));
    push_back(new Soppo(6,10));
    push_back(new Soppo(10,18));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights, "Soppo");
  }
};

struct PositionXGroup : public Group
{
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
  PositionXGroup()
  {
    push_back(new PositionX(1));
    push_back(new PositionX(2));
    push_back(new PositionX(3));
    push_back(new PositionX(4));
    push_back(new PositionX(5));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights, "PositionX");
  }
};

struct PositionYGroup : public Group
{
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
  PositionYGroup()
  {
    push_back(new PositionY(1));
    push_back(new PositionY(2));
    push_back(new PositionY(3));
    push_back(new PositionY(4));
    push_back(new PositionY(5));
    push_back(new PositionY(6));
    push_back(new PositionY(7));
    push_back(new PositionY(8));
    push_back(new PositionY(9));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights, "PositionY");
  }
};

class Features
{
  boost::ptr_vector<Group> groups;
  vector<Feature*> features;	// acquaintance
  vector<double> weights;
public:
  Features();
  void iterate();
  void verify() const;

  int makeRate(const NumEffectState& state, 
	       const MoveStack& history, Move move) const
  {
    int sum = 0;
    for (size_t i=0; i<features.size(); ++i) {
      if (features[i]->match(state, move, history))
	sum += 400*log10(weights[i]);
    }
    return sum;
  }
  const range_t range(size_t group) const
  {
    int first = 0;
    for (size_t i=0; i<groups.size(); ++i) {
      if (i == group)
	return std::make_pair(first, first+groups[i].size());
      first += groups[i].size();
    }
    assert(0);
    abort();
  }
private:
  void add(Feature *f)
  {
    features.push_back(f);
    groups.push_back(new Group(f));
  }
  void add(Group *g)
  {
    for (size_t i=0; i<g->size(); ++i) {
      features.push_back(&(*g)[i]);
    }
    groups.push_back(g);
  }

  void update(size_t g);
  void addPosition(size_t g, const NumEffectState& state, 
		   const MoveStack& history, Move selected,
		   valarray_t& wins, valarray_t& denominator) const;  

  class Thread;
  friend class Thread;
  void accumulate(size_t g, size_t first, size_t last, valarray_t& wins, valarray_t& denominator) const;

  void generate(const NumEffectState& state, const MoveStack& history,
		MoveLogProbVector& out) const;
};

Features::Features()
{
  add(new TakeBack());
  add(new TakeBack2());

  add(new CaptureGroup());

  add(new ContinueCapture());
  add(new DirectCheck());
  add(new OpenCheck());
  add(new Attacked());
  add(new Supported());
  add(new ToSupported());
  add(new Block());
  add(new Open());
  add(new Drop());

  add(new SoppoGroup());
  add(new PositionXGroup());
  add(new PositionYGroup());
  
  add(new Tataki());
  add(new PawnAttack());

  weights.resize(features.size(), 1.0);
  std::ifstream is(input_filename.c_str());
  for (size_t i=0; is && i<features.size(); ++i)
    is >> weights[i];
}

void Features::addPosition(size_t g, const NumEffectState& state, 
			   const MoveStack& history, Move selected,
			   valarray_t& wins, valarray_t& denominator) const
{
  const range_t range = this->range(g);
  for (int f=range.first; f<range.second; ++f)
    if (features[f]->match(state, selected, history))
      ++wins[f];

  MoveVector moves;
  LegalMoves::generate(state, moves);
  valarray_t sum_c(0.0, features.size()); // rich-men's style
  double sum_e = 0.0;
  for (size_t i=0; i<moves.size(); ++i) {
    Move m = moves[i];
    double product = 1.0;
    int count = 0;
    int match_id = -1;
    for (int j=0; j<(int)features.size(); ++j) {
      if (features[j]->match(state, m, history)) {
	product *= weights[j];
	++count;
	if (range.first <= j && j < range.second)
	  match_id = j;
      }
    }
    assert(count);
    sum_e += product;
    if (match_id >= 0)
      sum_c[match_id] += product / weights[match_id];
  }
  assert(sum_e > 0);
  for (int f=range.first; f<range.second; ++f)
    denominator[f] += sum_c[f]/sum_e;
}

struct Features::Thread
{
  const Features *features;
  size_t target;
  size_t first, last;
  valarray_t *wins, *denominator;
  Thread(const Features *a, size_t t, size_t f, size_t l, valarray_t *w, valarray_t *d)
    : features(a), target(t), first(f), last(l), wins(w), denominator(d)
  {
  }
  void operator()()
  {
    features->accumulate(target, first, last, *wins, *denominator);
  }
};

void Features::accumulate(size_t g, size_t first, size_t last, valarray_t& wins, valarray_t& denominator) const
{
  assert(wins.size() == features.size());

  KisenFile kisen_file(kisen_filename.c_str());
  for (size_t i=first; i<last; i++) {
    NumEffectState state(kisen_file.getInitialState());
    MoveStack history;
    const vector<Move> moves=kisen_file.getMoves(i);
    for (size_t j=0; j<moves.size(); j++) {
      const Position opponent_king 
	= state.getKingPosition(alt(state.getTurn()));
      const Player turn = state.getTurn();
      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      if (state.hasEffectBy(turn, opponent_king)) {
	std::cerr << "e"; // state;
	break;
      }
      if (j<2)
	goto next;
      if (! EffectUtil::isKingInCheck(turn, state)
	  && ImmediateCheckmate::hasCheckmateMove(turn, state))
	break;
      addPosition(g, state, history, moves[j], wins, denominator);
    next:
      ApplyMoveOfTurn::doMove(state, moves[j]);
      history.push(moves[j]);
    }
  }
}

void Features::update(size_t g)
{
  std::valarray<valarray_t> wins(valarray_t(0.0, features.size()), num_cpus);
  std::valarray<valarray_t> denominator(valarray_t(0.0, features.size()), num_cpus);
  assert(wins.size() == num_cpus);

  KisenFile kisen_file(kisen_filename.c_str());
  if (num_records==0)
    num_records=kisen_file.size();
  if (num_cpus == 1) {
    accumulate(g, 0, num_records, wins[0], denominator[0]);
  }
  else {
    size_t cur = 0;
    size_t last = num_records, step = (last - cur)/num_cpus;
    boost::ptr_vector<boost::thread> threads;  
    for (size_t i=0; i<num_cpus; ++i, cur += step) {
      size_t next = (i+1 == num_cpus) ? last : cur + step;
      threads.push_back(new boost::thread(Thread(this, g, cur, next, &wins[i], &denominator[i])));
    }
    for (size_t i=0; i<num_cpus; ++i) 
      threads[i].join();
  }

  const range_t range = this->range(g);
  for (int f=range.first; f<range.second; ++f) {
    double sum_win = 0, sum_denom = 0;
    for (size_t i=0; i<num_cpus; ++i) {
      sum_win += wins[i][f];
      sum_denom += denominator[i][f];
    }
#if 0
    std::cerr << "  " << std::setw(14) << features[f]->name() 
	      << " " << weights[f] << " => " << sum_win/sum_denom
	      << "  " << sum_wins << " / " << sum_denom
	      << "  " << 400*log10(sum_win/sum_denom) << "\n";
#endif
    if (sum_denom)
      weights[f] = sum_win/sum_denom;
  }
  groups[g].show(std::cerr, 12, range, weights);
}

void Features::iterate()
{
  for (int j=0; j<16; ++j) {
    std::cerr << "\nnew iteration " << j << "\n";
    for (size_t i=0; i<groups.size(); ++i) {
      update(i);
    }
    std::ofstream os(output_filename.c_str());
    for (size_t i=0; i<features.size(); ++i)
      os << weights[i] << "\n";
  }
}

void Features::generate(const NumEffectState& state, const MoveStack& history,
			MoveLogProbVector& out) const
{
  MoveVector moves;
  LegalMoves::generate(state, moves);
  for (size_t i=0; i<moves.size(); ++i) {
    out.push_back(MoveLogProb(moves[i], makeRate(state, history, moves[i])));
  }
  out.sortByProbabilityReverse();
}

void Features::verify() const
{
  KisenFile kisen_file(kisen_filename.c_str());
  if (num_records==0)
    num_records=kisen_file.size();
  MoveStack history;
  for (size_t i=0; i<num_records; i++) {
    NumEffectState state(kisen_file.getInitialState());
    const vector<Move> moves=kisen_file.getMoves(i);
    for (size_t j=0; j<moves.size(); j++) {
      const Position opponent_king 
	= state.getKingPosition(alt(state.getTurn()));
      const Player turn = state.getTurn();
      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      if (state.hasEffectBy(turn, opponent_king)) {
	std::cerr << "e"; // state;
	break;
      }
      if (j<2)
	goto next;
      if (! EffectUtil::isKingInCheck(turn, state)
	  && ImmediateCheckmate::hasCheckmateMove(turn, state))
	break;
      
      {
	MoveLogProbVector moves;
	generate(state, history, moves);
	std::cerr << state << moves;
      }
    next:
      ApplyMoveOfTurn::doMove(state, moves[j]);
      history.push(moves[j]);
    }
  }
}


void analyze()
{
  Features f;
  if (verify)
    f.verify();
  else
    f.iterate();
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
