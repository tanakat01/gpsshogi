/* rating.cc
 */
// http://remi.coulom.free.fr/Amsterdam2007/

#include "osl/checkmate/immediateCheckmate.h"
#include "osl/checkmate/checkmateIfCapture.h"
#include "osl/eval/pieceEval.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/state/numEffectState.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/effect_util/shadowEffect.h"
#include "osl/effect_util/additionalEffect.h"
#include "osl/effect_util/sendOffPosition.h"
#include "osl/move_classifier/check_.h"
#include "osl/move_classifier/moveAdaptor.h"
#include "osl/record/kisen.h"
#include "osl/record/csaRecord.h"
#include "osl/apply_move/applyMove.h"
#include "osl/container/moveVector.h"
#include "osl/container/moveStack.h"
#include "osl/container/moveLogProbVector.h"
#include "osl/stat/average.h"
#include "osl/stat/histogram.h"

#include <boost/thread/thread.hpp>
#include <boost/ptr_container/ptr_vector.hpp>
#include <boost/program_options.hpp>
#include <boost/filesystem/path.hpp>
#include <boost/filesystem/operations.hpp>
#include <algorithm>
#include <valarray>
#include <string>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <unistd.h>

using namespace osl;

namespace po = boost::program_options;
typedef std::valarray<double> valarray_t;
typedef std::pair<int,int> range_t;

void analyze();

size_t kisen_start, num_records;
std::string kisen_filename;
int verbose;
std::string output_directory, input_directory;
bool verify;
std::string csa_filename;
size_t num_cpus;

int main(int argc, char **argv)

{
  nice(20);
  po::options_description options("all_options");
  options.add_options()
    ("num-records,n",
     po::value<size_t>(&num_records)->default_value(100),
     "number of records to be analyzed (all if 0)")
    ("kisen-file,k",
     po::value<std::string>(&kisen_filename)->default_value("../../data/kisen/01.kif"),
     "filename for records to be analyzed")
    ("kisen-start",
     po::value<size_t>(&kisen_start)->default_value(0),
     "start id of kisen records")
    ("output,o",
     po::value<std::string>(&output_directory)->default_value("./new-data"),
     "directory for storng rating conputed")
    ("load,l",
     po::value<std::string>(&input_directory)->default_value("./data"),
     "directory for initial rating")
    ("num-cpus,N",
     po::value<size_t>(&num_cpus)->default_value(1),
     "number cpus to be used")
    ("verify",
     po::value<bool>(&verify)->default_value(false),
     "verify instead of learn")
    ("csa-filename",
     po::value<std::string>(&csa_filename)->default_value(""),
     "position of csa filename for verify")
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

struct RatingEnv
{
  MoveStack history;
  Position8 sendoffs;
};

/* ------------------------------------------------------------------------- */

class Feature
{
  std::string my_name;
public:
  Feature(const std::string& name) : my_name(name)
  {
  }
  virtual ~Feature();
  virtual bool match(const NumEffectState& state, Move, const RatingEnv&) const =0;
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
  bool match(const NumEffectState&, Move move, const RatingEnv& env) const
  {
    return env.history.hasLastMove() && move.to() == env.history.lastMove().to();
  }
};

class TakeBack2 : public Feature
{
public:
  TakeBack2() : Feature("TakeBack2")
  {
  }
  bool match(const NumEffectState&, Move move, const RatingEnv& env) const
  {
    return env.history.hasLastMove(2)
      && move.to() == env.history.lastMove().to()
      && move.to() == env.history.lastMove(2).to();
  }
};

class Capture : public Feature
{
public:
  enum { INF = 999999 };
private:
  int first, last;
  static const std::string name(int first, int last) 
  {
    std::ostringstream os;
    os << "(";
    if (first == -INF)
      os << "-inf";
    else
      os << first;
    os << " <= )";
    return os.str();
  }
public:
  Capture(int f, int l) : Feature(name(f, l)), first(f), last(l) {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    int see = PieceEval::computeDiffAfterMoveForRP(state, move);
    see = see*100/128;
    return first <= see && see < last;
  }
};

const CArray<const char*,3> check_property = {{ "Direct", "Open", "Both" }};
class Check : public Feature
{
  int property;
public:
  Check(int p) : Feature(check_property[p]), property(p) {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    using namespace osl::move_classifier;
    if (property == 0)
      return PlayerMoveAdaptor<osl::move_classifier::DirectCheck>::isMember(state, move)
	&& ! ConditionAdaptor<osl::move_classifier::OpenCheck>::isMember(state, move);
    if (property == 1)
      return ! PlayerMoveAdaptor<osl::move_classifier::DirectCheck>::isMember(state, move)
	&& ConditionAdaptor<osl::move_classifier::OpenCheck>::isMember(state, move);
    return PlayerMoveAdaptor<osl::move_classifier::DirectCheck>::isMember(state, move)
      && ConditionAdaptor<osl::move_classifier::OpenCheck>::isMember(state, move);
  }
};

class CheckmateIfCapture : public Feature
{
public:
  CheckmateIfCapture() : Feature("CheckmateCap") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return checkmate::CheckmateIfCapture::effectiveAttack
      (const_cast<NumEffectState&>(state), move, 0); // XXX: evil cast
  }
};

class SendOff : public Feature
{
public:
  SendOff() : Feature("SendOff") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    return env.sendoffs.isMember(move.to());
  }
};

template <int Max>
struct CountEffectT
{
  int attack, defense;
  CountEffectT(int a, int d) : attack(a), defense(d)
  {
  }
  static std::pair<int,int> count(const NumEffectState& state, Position position) 
  {
    int attack = 0, defense = 0;
    if (position.isOnBoard()) {
      assert(position.isOnBoard());
      const Player turn = state.getTurn();
      attack = std::min(Max, state.countEffect(turn, position));
      defense = std::min(Max, state.countEffect(alt(turn), position));
      if (attack && (attack < Max))
	attack = std::min(Max, attack+AdditionalEffect::count2(state, position, turn));
      if (defense && (defense < Max))
	defense = std::min(Max, defense+AdditionalEffect::count2(state, position, alt(turn)));
    }
    return std::make_pair(attack, defense);
  }
  bool match(const NumEffectState& state, Position position) const
  {
    std::pair<int,int> ad = count(state, position);
    return attack == ad.first && defense == ad.second;
  }
  static std::string name(int attack, int defense) 
  {
    std::ostringstream ss;
    ss << attack << defense;
    return ss.str();
  }
  static int index(const NumEffectState& state, Position position) 
  {
    std::pair<int,int> ad = count(state, position);
    return ad.first*(Max+1)+ad.second;
  }
};

typedef CountEffectT<1> CountEffect1;
typedef CountEffectT<2> CountEffect2;

/** 移動元へのきき。attack defense は言葉の意味と逆で自分がattack */
class FromEffect : public Feature, CountEffect2
{
public:
  FromEffect(int attack, int defense) 
    : Feature("FE"+CountEffect2::name(attack, defense)), CountEffect2(attack, defense) {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return ! move.isDrop() && CountEffect2::match(state, move.from());
  }
};

class PtypeAttacked : public Feature
{
  Ptype self, attack;
public:
  PtypeAttacked(Ptype s, Ptype a) 
    : Feature(std::string(Ptype_Table.getCsaName(s))+"<"+Ptype_Table.getCsaName(a)), 
      self(s), attack(a)
  {
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return move.oldPtype() == self
      && ! move.isDrop()
      && EffectUtil::cheapestPiece(alt(move.player()), state, move.from()).ptype()== attack;
  }
};

class ToSupported : public Feature
{
public:
  ToSupported() : Feature("ToSupported") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return state.hasEffectBy(move.player(), move.to());
  }
};

class ShadowEffect1 : public Feature
{
public:
  ShadowEffect1() : Feature("ShadowEffect1") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return ShadowEffect::count2(state, move.to(), move.player()) == 1;
  }
};

class ShadowEffect2 : public Feature
{
public:
  ShadowEffect2() : Feature("ShadowEffect2") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return ShadowEffect::count2(state, move.to(), move.player()) == 2;
  }
};

class Block : public Feature
{
  int property;
public:
  Block(int p) : Feature((p == 0 ? "Block" : (p == 1 ? "BlockSelf" : "BlockBoth"))), property(p) {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    const bool block = state.hasEffectByPtype<LANCE>(alt(move.player()), move.to())
      || state.hasEffectByPtype<BISHOP>(alt(move.player()), move.to())
      || state.hasEffectByPtype<ROOK>(alt(move.player()), move.to());
    const bool block_self = state.hasEffectByPtype<LANCE>(move.player(), move.to())
      || state.hasEffectByPtype<BISHOP>(move.player(), move.to())
      || state.hasEffectByPtype<ROOK>(move.player(), move.to());
    if (property == 0)
      return block && !block_self;
    if (property == 1)
      return !block && block_self;
    return block && block_self;
  }
};

class Open : public Feature
{
public:
  Open() : Feature("Open") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (move.isDrop())
      return false;
    return state.hasEffectByPtype<LANCE>(move.player(), move.from())
      || state.hasEffectByPtype<BISHOP>(move.player(), move.from())
      || state.hasEffectByPtype<ROOK>(move.player(), move.from());
  }
};

class ContinueCapture : public Feature
{
public:
  ContinueCapture() : Feature("Cont.Capture") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    return env.history.hasLastMove(2) && env.history.lastMove(2).to() == move.from();
  }
};

class Karanari : public Feature
{
public:
  Karanari() : Feature("Karanari") {}
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return move.isPromote() && move.capturePtype() == PTYPE_EMPTY
      && isMajorBasic(move.oldPtype()) && move.from().canPromote(move.player())
      && move.to().canPromote(move.player());
  }
};

class RookDefense : public Feature
{
public:
  RookDefense() : Feature("RookDefense") 
  {
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (move.isDrop())
      return false;
    Piece rook1 = state.getPieceOf(PtypeTraits<ROOK>::indexMin);
    Piece rook2 = state.getPieceOf(PtypeTraits<ROOK>::indexMin + 1);
    if (move.from() == rook2.position()) 
      std::swap(rook1, rook2);
    if (move.from() != rook1.position() 
	|| rook2.position().isPieceStand()
	|| rook2.owner() == move.player()
	|| rook2.position().x() != move.to().x())
      return false;
    return (move.to().y() - rook2.position().y())*playerToMul(move.player()) > 0;
  }
};

struct DropPtype
{
  Ptype ptype;
  bool drop;
  DropPtype(Ptype p, bool d) : ptype(p), drop(d)
  {
  }
  bool match(Move m) const
  {
    return (m.ptype() == ptype) && (m.isDrop() == drop);
  }
  static std::string name(Ptype ptype, bool drop) 
  {
    return std::string(Ptype_Table.getCsaName(ptype)) + (drop ? "d" : "m");
  }
  enum { UNIT = PTYPE_MAX+1-PTYPE_PIECE_MIN + (PTYPE_MAX+1 - (PTYPE_BASIC_MIN+1)) };
  static int index(Move move) 
  {
    const Ptype ptype = move.ptype();
    int index;
    if (! isBasic(ptype) || ptype == KING)
      index = ptype - PTYPE_PIECE_MIN;
    else
      index = (PTYPE_BASIC_MIN+1-PTYPE_PIECE_MIN) + (ptype - (PTYPE_BASIC_MIN+1))*2 + move.isDrop();
    return index;
  }
};

class RelativeKingX : public Feature, DropPtype
{
  int x;
  bool attack;
public:
  static const std::string name(int x, bool /*attack*/) 
  {
    std::ostringstream os;
    os << "X" << x;
    return os.str();
  }
  RelativeKingX(int ix, bool a, Ptype ptype, bool drop) 
    : Feature(name(ix,a)+DropPtype::name(ptype, drop)), DropPtype(ptype, drop), x(ix), attack(a) {}
  static int makeX(bool attack, const NumEffectState& state, Move move) 
  {
    const Position king = state.getKingPosition(attack ? alt(move.player()) : move.player());
    return abs(move.to().x() - king.x());
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (! DropPtype::match(move))
      return false;
    return makeX(attack, state, move) == x;
  }
};

class RelativeKingY : public Feature, DropPtype
{
  int y;
  bool attack;
public:
  static const std::string name(int y, bool /*attack*/) 
  {
    std::ostringstream os;
    os << "Y" << y;
    return os.str();
  }
  RelativeKingY(int iy, bool a, Ptype ptype, bool drop) 
    : Feature(name(iy,a)+DropPtype::name(ptype, drop)), DropPtype(ptype, drop), y(iy), attack(a) {}
  static int makeY(bool attack, const NumEffectState& state, Move move)
  {
    const Position king = state.getKingPosition(attack ? alt(move.player()) : move.player());
    int diff = move.to().y() - king.y();
    if (move.player() == WHITE)
      diff = -diff;
    return diff;
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (! DropPtype::match(move))
      return false;
    return makeY(attack, state, move) == y;
  }
};

class PositionX : public Feature, DropPtype
{
  int x;
  static const std::string name(int x) 
  {
    std::ostringstream os;
    os << "PX" << x << "-";
    return os.str();
  }
public:
  PositionX(int ix, Ptype ptype, bool drop) 
    : Feature(name(ix)+DropPtype::name(ptype, drop)), DropPtype(ptype, drop), x(ix) {}
  static int makeX(Move move)
  {
    int mx = move.to().x();
    if (mx > 5)
      mx = 10-mx;
    return mx;
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (! DropPtype::match(move))
      return false;
    return x == makeX(move);
  }
};

class PositionY : public Feature, DropPtype
{
  int y;
  static const std::string name(int y) 
  {
    std::ostringstream os;
    os << "PY" << y << "-";
    return os.str();
  }
public:
  PositionY(int iy, Ptype ptype, bool drop) 
    : Feature(name(iy)+DropPtype::name(ptype, drop)), DropPtype(ptype, drop), y(iy) {}
  static int makeY(Move move) 
  {
    int my = move.to().y();
    if (move.player() == WHITE)
      my = 10 - my;
    return my;
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (! DropPtype::match(move))
      return false;
    return y == makeY(move);
  }
};

class Pattern : public Feature, CountEffect2
{
  Direction direction;
  Ptype self, target;
  bool same;
  static const std::string name(Direction d, Ptype self, Ptype target, bool same) 
  {
    std::ostringstream os;
    os << d << "-" << Ptype_Table.getCsaName(self) << "-" 
       << Ptype_Table.getCsaName(target) << (same ? "=" : "!");
    return os.str();
  }
public:
  Pattern(Direction d, Ptype s, Ptype t, bool ss, int attack, int defense) 
    : Feature(name(d, s, t, ss)+CountEffect2::name(attack, defense)), CountEffect2(attack, defense),
      direction(d), self(s), target(t), same(ss)
  {
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (move.ptype() != self)
      return false;
    const Position position = Board_Table.nextPosition(move.player(), move.to(), direction);
    const Piece p = (position == move.from()) ? Piece::EMPTY() : state.getPieceAt(position);
    if (p.ptype() != target)
      return false;
    if (! CountEffect2::match(state, position))
      return false;
    if (!isPiece(target))
      return true;
    return same == (p.owner() == move.player());
  }
};

typedef std::pair<Piece,Position> PiecePosition;
struct LongTarget : CountEffect2
{
  Ptype target;
  bool promotable, same;
  LongTarget(Ptype t, bool p, bool s, int attack, int defense)
    : CountEffect2(attack, defense), target(t), promotable(p), same(s)
  {
  }
  static bool isPromotable(Move move, Position position) 
  {
    assert(position.isOnBoard());
    return position.canPromote(move.player()) || (! move.isDrop() && move.to().canPromote(move.player()));
  }
  bool match(const NumEffectState& state, Move move, PiecePosition p) const
  {
    if (p.first.ptype() != target)
      return false;
    if (target == PTYPE_EDGE)
      return true;
    if (isPromotable(move, p.second) != promotable)
      return false;
    if (! CountEffect2::match(state, p.second))
      return false;
    if (! p.first.isPiece())
      return true;
    return same == (p.first.owner() == move.player());
  }
  const std::string name() const
  {
    std::ostringstream os;
    os << Ptype_Table.getCsaName(target)
       << (same ? "=" : "!") << (promotable ? "p" : "-");
    return os.str() + CountEffect2::name(attack, defense);
  }
};

struct LongTarget2
{
  Ptype target;
  bool same;
  LongTarget2(Ptype t, bool s) : target(t), same(s)
  {
  }
  bool match(const NumEffectState& state, Move move, Piece p) const
  {
    if (p.ptype() != target)
      return false;
    assert(! p.isEmpty());
    if (! isPiece(target))
      return true;
    return same == (p.owner() == move.player());
  }
  const std::string name() const
  {
    std::ostringstream os;
    os << Ptype_Table.getCsaName(target)
       << (same ? "=" : "!");
    return os.str();
  }
};

/**
 * direction方向に空白を進み、駒を探す
 * - 駒を発見 -> その駒
 * - 盤の外
 * -- その手前が空白 -> その空白
 * -- その手前がスタート地点 -> PTYPE_EDGE
 */
const PiecePosition nextPieceOrEnd(const SimpleState& state, Position start, Player player, Direction direction) 
{
  Position cur = start;
  assert(cur.isOnBoard());
  const Offset diff = Board_Table.getOffset(player, direction);
  assert(! diff.zero());
  cur += diff;
  while (state.getPieceAt(cur) == Piece::EMPTY())
    cur += diff;
  const Piece p = state.getPieceAt(cur);
  if (! p.isEdge())
    return std::make_pair(p, cur);
  cur -= diff;
  assert(cur.isOnBoard());
  if (cur == start)
    return std::make_pair(p, cur); // EDGE
  return std::make_pair(state.getPieceOnBoard(cur), cur); // EMPTY
}

class PatternLong : public Feature
{
  Direction direction;
  Ptype self;
  LongTarget target;
  static const std::string name(Direction d, Ptype self)
  {
    std::ostringstream os;
    os << d << "-" << Ptype_Table.getCsaName(self);
    return os.str();
  }
public:
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
  PatternLong(Direction d, Ptype s, LongTarget t) 
    : Feature(name(d, s)+"-"+t.name()), direction(d), self(s), target(t)
  {
    assert(unpromote(s) == LANCE || unpromote(s) == BISHOP || unpromote(s) == ROOK);
  }
  static const PiecePosition find(const NumEffectState& state, Move move, Direction direction) 
  {
    PiecePosition p = nextPieceOrEnd(state, move.to(), move.player(), direction);
    if (p.second == move.from())
      p = nextPieceOrEnd(state, p.second, move.player(), direction);
    return p;
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (move.ptype() != self)
      return false;
    PiecePosition pp = find(state, move, direction);
    return target.match(state, move, pp);
  }
};

class PatternLong2 : public Feature
{
  Direction direction;
  Ptype self;
  LongTarget2 target2;
  static const std::string name(Direction d, Ptype self)
  {
    std::ostringstream os;
    os << d << "-" << Ptype_Table.getCsaName(self);
    return os.str();
  }
public:
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
  PatternLong2(Direction d, Ptype s, LongTarget2 t2) 
    : Feature(name(d, s)+"--"+t2.name()), direction(d), self(s), target2(t2)
  {
    assert(unpromote(s) == LANCE || unpromote(s) == BISHOP || unpromote(s) == ROOK);
  }
  static const Piece find(const NumEffectState& state, Move move, Direction direction) 
  {
    Piece p = state.nextPiece(move.to(), Board_Table.getOffset(move.player(), direction));
    if (p.isPiece() && p.position() == move.from())
      p = state.nextPiece(move.to(), Board_Table.getOffset(move.player(), direction));
    return p;
  }
  bool match(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    if (move.ptype() != self)
      return false;
    const Piece p = find(state, move, direction);
    return target2.match(state, move, p);
  }
};


/* ------------------------------------------------------------------------- */

/** mutually exclusive set of features */
struct Group : public boost::ptr_vector<Feature> 
{
  std::string group_name;
  
  Group(const std::string& name) : group_name(name) {}
  Group(Feature *f) : group_name(f->name()) { push_back(f); }
  virtual ~Group();
  virtual void show(std::ostream&, int name_width, const range_t& range, 
		    const vector<double>& weights) const;

  /** @return -1 if not found */
  virtual int findMatch(const NumEffectState& state, Move m, const RatingEnv& env) const
  {
    for (size_t j=0; j<size(); ++j) {
      if ((*this)[j].match(state, m, env)) 
	return j;
    }
    return -1;
  }

  void showMinMax(std::ostream& os, int name_width, const range_t& range, 
		  const vector<double>& weights) const;
  void showAll(std::ostream& os, int name_width, const range_t& range, 
	       const vector<double>& weights) const
  {
    showMinMax(os, name_width, range, weights);
    for (size_t i=0; i<size(); ++i) {
      os << " " << (*this)[i].name() << " " << 400*log10(weights[i+range.first]);
    }
    os << "\n";
  }
  void showTopN(std::ostream& os, int name_width, const range_t& range, 
		const vector<double>& weights, int n) const;
  void saveResult(const std::string& directory, const range_t& range, 
		  const vector<double>& weights) const;
  void load(const std::string& directory, const range_t& range, 
	    vector<double>& weights) const;
};

Group::~Group()
{
}

void Group::saveResult(const std::string& directory, const range_t& range, 
		       const vector<double>& weights) const
{
  {
    boost::filesystem::path dir(directory);
    boost::filesystem::create_directory(dir);
  }
  
  std::string filename = directory + "/" + group_name + ".txt";
  std::ofstream os(filename.c_str());
  for (int i=range.first; i<range.second; ++i)
    os << std::setprecision(8) << weights[i] << "\n";
}

void Group::load(const std::string& directory, const range_t& range, 
		 vector<double>& weights) const
{  
  std::string filename = directory + "/" + group_name + ".txt";
  std::ifstream is(filename.c_str());
  for (int i=range.first; i<range.second; ++i)
    is >> weights[i];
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
		       const vector<double>& weights) const 
{
  double min = 10000000000, max = -min;
  for (size_t i=0; i<size(); ++i) {
    min = std::min(min, 400*log10(weights[i+range.first]));
    max = std::max(max, 400*log10(weights[i+range.first]));
  }
  os << std::setw(name_width) 
     << group_name
     << "  [" << min << " -- " << max << "] ";
}

void Group::showTopN(std::ostream& os, int name_width, const range_t& range, 
		     const vector<double>& weights, int n) const
{
  if ((int)weights.size() <= n*2)
    return showAll(os, name_width, range, weights);
  showMinMax(os, name_width, range, weights);
  vector<double> w;
  w.reserve(size());
  for (int i=range.first; i<range.second; ++i)
    w.push_back(weights[i]);
  std::sort(w.begin(), w.end());
  for (int i=0; i<n; ++i) {
    double value = w[size()-1-i];
    int j=range.first;
    for (; j<range.second; ++j)
      if (weights[j] == value)
	break;
    os << " " << (*this)[j-range.first].name() << " " << 400*log10(value);
  }
  os << " ... ";
  for (int i=0; i<n; ++i) {
    double value = w[n-1-i];
    int j=range.first;
    for (; j<range.second; ++j)
      if (weights[j] == value)
	break;
    os << " " << (*this)[j-range.first].name() << " " << 400*log10(value);
  }  
  os << "\n";
}

struct TakeBackGroup : public Group
{
  TakeBackGroup() : Group("TakeBack")
  {
    push_back(new TakeBack());
    push_back(new TakeBack2());
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    const Position to = move.to();
    if (! env.history.hasLastMove() || env.history.lastMove().to() != to)
      return -1;
    if (! env.history.hasLastMove(2) || env.history.lastMove(2).to() != to)
      return 0;
    return 1;
  }
};

struct CaptureGroup : public Group
{
  vector<int> see_range;
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
  CaptureGroup() : Group("Capture")
  {
    see_range.push_back(-Capture::INF);
    see_range.push_back(-1050);
    see_range.push_back(-850);
    see_range.push_back(-650);
    see_range.push_back(-450);
    see_range.push_back(-250);
    see_range.push_back(-50);
    see_range.push_back(51);
    see_range.push_back(251);
    see_range.push_back(451);
    see_range.push_back(651);
    see_range.push_back(851);
    see_range.push_back(1051);
    see_range.push_back(Capture::INF);
    for (size_t i=0; i<see_range.size()-1; ++i)
      push_back(new Capture(see_range[i],see_range[i+1]));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    int see = PieceEval::computeDiffAfterMoveForRP(state, move);
    see = see*100/128;
    for (size_t i=0; i<see_range.size()-1; ++i) {
      if (see < see_range[i+1]) {
	assert((*this)[i].match(state, move, env));
	return i;
      }
    }
    assert(0);
    abort();
  }
};

struct CheckGroup : public Group
{
  CheckGroup() : Group("Check")
  {
    for (int i=0; i<3; ++i)
      push_back(new Check(i));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    using namespace osl::move_classifier;
    const bool direct = PlayerMoveAdaptor<osl::move_classifier::DirectCheck>::isMember(state, move);
    const bool open = ConditionAdaptor<osl::move_classifier::OpenCheck>::isMember(state, move);
    const int index = direct + open*2 - 1;
    if (index >= 0)
      assert((*this)[index].match(state, move, env));
    return index;
  }
};

struct FromEffectGroup : public Group
{
  FromEffectGroup() : Group("FromEffect")
  {
    for (int a=0; a<3; ++a)
      for (int d=0; d<3; ++d)
	push_back(new FromEffect(a, d));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    if (move.isDrop())
      return -1;
    const int index = CountEffect2::index(state, move.from());
    assert((*this)[index].match(state, move, env));
    return index;    
  }
};

struct PtypeAttackedGroup : public Group
{
  PtypeAttackedGroup() : Group("PtypeAttacked")
  {
    for (int s=PTYPE_PIECE_MIN; s<=PTYPE_MAX; ++s) {
      for (int a=PTYPE_MIN; a<=PTYPE_MAX; ++a) {
	push_back(new PtypeAttacked(static_cast<Ptype>(s), static_cast<Ptype>(a)));
      }
    }
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    if (move.isDrop())
      return -1;
    const Ptype self = move.oldPtype();
    const Ptype attack = EffectUtil::cheapestPiece(alt(move.player()), state, move.from()).ptype();
    const int index = self*(PTYPE_MAX+1-PTYPE_MIN)+attack;
    assert((*this)[index].match(state, move, env));
    return index;    
  }
};

struct ShadowEffectGroup : public Group
{
  ShadowEffectGroup() : Group("ShadowEffect")
  {
    push_back(new ShadowEffect1());
    push_back(new ShadowEffect2());
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv&) const
  {
    return ShadowEffect::count2(state, move.to(), move.player()) -1;
  }
};

struct BlockGroup : public Group
{
  BlockGroup() : Group("Block")
  {
    push_back(new Block(0));
    push_back(new Block(1));
    push_back(new Block(2));
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showAll(os, name_width, range, weights);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    const bool block = state.hasEffectByPtype<LANCE>(alt(move.player()), move.to())
      || state.hasEffectByPtype<BISHOP>(alt(move.player()), move.to())
      || state.hasEffectByPtype<ROOK>(alt(move.player()), move.to());
    const bool block_self = state.hasEffectByPtype<LANCE>(move.player(), move.to())
      || state.hasEffectByPtype<BISHOP>(move.player(), move.to())
      || state.hasEffectByPtype<ROOK>(move.player(), move.to());
    const int index = block + block_self*2 -1;
    if (index >= 0)
      assert((*this)[index].match(state, move, env));
    return index;
  }
};

struct RelativeKingXGroup : public Group
{
  bool attack;
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
  RelativeKingXGroup(bool a) : Group(a ? "KingRelAX" : "KingRelDX"), attack(a)
  {
    for (int x=0; x<9; ++x) {
      for (int s=PTYPE_PIECE_MIN; s<=PTYPE_BASIC_MIN; ++s) { // we cannot drop KING 
	push_back(new RelativeKingX(x, a, static_cast<Ptype>(s), false));
      }
      for (int s=PTYPE_BASIC_MIN+1; s<=PTYPE_MAX; ++s) {
	push_back(new RelativeKingX(x, a, static_cast<Ptype>(s), false));
	push_back(new RelativeKingX(x, a, static_cast<Ptype>(s), true));
      }
    }
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    int index = DropPtype::UNIT*RelativeKingX::makeX(attack, state, move);
    index += DropPtype::index(move);
    assert((*this)[index].match(state, move, env));
    return index;    
  }  
};

struct RelativeKingYGroup : public Group
{
  bool attack;
  RelativeKingYGroup(bool a) : Group(a ? "KingRelAY" : "KingRelDY"), attack(a)
  {
    for (int y=-8; y<9; ++y) {
      for (int s=PTYPE_PIECE_MIN; s<=PTYPE_BASIC_MIN; ++s) { // we cannot drop KING 
	push_back(new RelativeKingY(y, a, static_cast<Ptype>(s), false));
      }
      for (int s=PTYPE_BASIC_MIN+1; s<=PTYPE_MAX; ++s) {
	push_back(new RelativeKingY(y, a, static_cast<Ptype>(s), false));
	push_back(new RelativeKingY(y, a, static_cast<Ptype>(s), true));
      }
    }
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    int index = DropPtype::UNIT * (RelativeKingY::makeY(attack, state, move)+8);
    index += DropPtype::index(move);
    assert((*this)[index].match(state, move, env));
    return index;
  }  
};

struct PositionXGroup : public Group
{
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
    PositionXGroup() : Group("PositionX")
  {
    for (int x=1; x<=5; ++x) {
      for (int s=PTYPE_PIECE_MIN; s<=PTYPE_BASIC_MIN; ++s) { // we cannot drop KING 
	push_back(new PositionX(x, static_cast<Ptype>(s), false));
      }
      for (int s=PTYPE_BASIC_MIN+1; s<=PTYPE_MAX; ++s) {
	push_back(new PositionX(x, static_cast<Ptype>(s), false));
	push_back(new PositionX(x, static_cast<Ptype>(s), true));
      }
    }
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    int index = DropPtype::UNIT*(PositionX::makeX(move)-1);
    index += DropPtype::index(move);
    assert((*this)[index].match(state, move, env));
    return index;    
  }
};

struct PositionYGroup : public Group
{
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
    PositionYGroup() : Group("PositionY")
  {
    for (int y=1; y<=9; ++y) {
      for (int s=PTYPE_PIECE_MIN; s<=PTYPE_BASIC_MIN; ++s) { // we cannot drop KING 
	push_back(new PositionY(y, static_cast<Ptype>(s), false));
      }
      for (int s=PTYPE_BASIC_MIN+1; s<=PTYPE_MAX; ++s) {
	push_back(new PositionY(y, static_cast<Ptype>(s), false));
	push_back(new PositionY(y, static_cast<Ptype>(s), true));
      }
    }
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
  {
    int index = DropPtype::UNIT*(PositionY::makeY(move)-1);
    index += DropPtype::index(move);
    assert((*this)[index].match(state, move, env));
    return index;    
  }
};

struct PatternGroup : public Group
{
  static std::string name(Direction direction) 
  {
    std::ostringstream ss;
    ss << "Pattern" << direction;
    return ss.str();
  }
  Direction direction;
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
    PatternGroup(Direction d) : Group(name(d)), direction(d)
  {
    for (int attack=0; attack<3; ++attack) {
      for (int defense=0; defense<3; ++defense) {
	for (int s=PTYPE_PIECE_MIN; s<= PTYPE_MAX; ++s) {
	  for (int t=PTYPE_PIECE_MIN; t<= PTYPE_MAX; ++t) {
	    push_back(new Pattern(d, static_cast<Ptype>(s), static_cast<Ptype>(t), true, attack, defense));
	    push_back(new Pattern(d, static_cast<Ptype>(s), static_cast<Ptype>(t), false, attack, defense));
	  }
	  push_back(new Pattern(d, static_cast<Ptype>(s), PTYPE_EMPTY, true, attack, defense));
	  push_back(new Pattern(d, static_cast<Ptype>(s), PTYPE_EDGE, true, attack, defense)); // redundant
	}
      }
    }
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move m, const RatingEnv&) const;
};

int PatternGroup::findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
{
  const Ptype self = move.ptype();
  const Position position = Board_Table.nextPosition(move.player(), move.to(), direction);
  const Piece p = (position == move.from()) ? Piece::EMPTY() : state.getPieceAt(position);
  const Ptype target = p.ptype();
  const int base = CountEffect2::index(state, position) 
    * (PTYPE_MAX+1-PTYPE_PIECE_MIN) * ((PTYPE_MAX+1 - PTYPE_PIECE_MIN)*2 +2);

  int index = base + (self - PTYPE_PIECE_MIN)*((PTYPE_MAX+1 - PTYPE_PIECE_MIN)*2 +2);
  if (!isPiece(target)) {
    index += (PTYPE_MAX+1-PTYPE_PIECE_MIN)*2 + (target == PTYPE_EMPTY ? 0 : 1);
  }
  else {
    index += (target - PTYPE_PIECE_MIN)*2 + (p.owner() != move.player());
  }
  assert((*this)[index].match(state, move, env));
  return index;
}

const CArray<Direction,4> rook_direction4 = {{ U, L, D, R }};
const CArray<Direction,4> bishop_direction4 = {{ UL, DL, DR, UR }};

class PatternLongGroup : public Group
{
  static std::string name(int direction_id)
  {
    std::ostringstream ss;
    ss << "PatLong" << direction_id;
    return ss.str();
  }
  int direction_id;
public:
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
    PatternLongGroup(int d) 
      : Group(name(d)), direction_id(d)
  {
    const CArray<Ptype,5> self_list = {{ ROOK, PROOK, BISHOP, PBISHOP, LANCE }};
    for (int s=0; s<((d == 0) ? 5 : 4); ++s) {
      const Ptype self = self_list[s];
      const Direction direction = makeDirection(self);
      for (int attack=0; attack<3; ++attack) {
	for (int defense=0; defense<3; ++defense) {
	  for (int t=PTYPE_PIECE_MIN; t<= PTYPE_MAX; ++t) {
	    push_back(new PatternLong(direction, self, LongTarget(static_cast<Ptype>(t), true,  true, attack, defense)));
	    push_back(new PatternLong(direction, self, LongTarget(static_cast<Ptype>(t), true,  false, attack, defense)));
	    push_back(new PatternLong(direction, self, LongTarget(static_cast<Ptype>(t), false, true, attack, defense)));
	    push_back(new PatternLong(direction, self, LongTarget(static_cast<Ptype>(t), false, false, attack, defense)));
	  }
	  push_back(new PatternLong(direction, self, LongTarget(PTYPE_EMPTY, true,  true, attack, defense)));
	  push_back(new PatternLong(direction, self, LongTarget(PTYPE_EMPTY, false,  true, attack, defense)));
	}
      }
      push_back(new PatternLong(direction, self, LongTarget(PTYPE_EDGE, true, true, 0, 0)));
    }
  }

  Direction makeDirection(Ptype ptype) const 
  {
    return (unpromote(ptype) == BISHOP) ? bishop_direction4[direction_id] : rook_direction4[direction_id];
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move m, const RatingEnv& env) const;
};

int PatternLongGroup::findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
{  
  const size_t unit = ((PTYPE_MAX+1-PTYPE_PIECE_MIN)*4+2)*9+1;
  const Ptype self = move.ptype();
  int base = 0;
  switch (self) {
  case ROOK:
    break;
  case PROOK:
    base += unit; break;
  case BISHOP:
    base += unit*2; break;
  case PBISHOP:
    base += unit*3; break;
  case LANCE:
    if (direction_id != 0)
      return -1;
    base += unit*4; break;
  default:
    return -1;
  }
  const Direction direction = makeDirection(self);
  const PiecePosition pp = PatternLong::find(state, move, direction);

  int index = base;
  if (! pp.first.isPiece()) {
    index += unit - 1;
  } else {
    index += ((PTYPE_MAX+1-PTYPE_PIECE_MIN)*4+2)*CountEffect2::index(state, pp.second);
    if (pp.first.isEmpty()) {
      index += (PTYPE_MAX+1-PTYPE_PIECE_MIN)*4;
      index += ! LongTarget::isPromotable(move, pp.second);
    }
    else {
      assert(pp.first.isPiece());
      index += (pp.first.ptype()-PTYPE_PIECE_MIN)*4;
      index += (! LongTarget::isPromotable(move, pp.second))*2;
      index += (pp.first.owner() != move.player());
    }
  }
  assert((*this)[index].match(state, move, env));
  return index;
}

class PatternLongGroup2 : public Group
{
  static std::string name(int direction_id)
  {
    std::ostringstream ss;
    ss << "PatLong2" << direction_id;
    return ss.str();
  }
  int direction_id;
public:
#ifdef __GNUC__
  __attribute__ ((noinline))
#endif
    PatternLongGroup2(int d) 
      : Group(name(d)), direction_id(d)
  {
    const CArray<Ptype,5> self_list = {{ ROOK, PROOK, BISHOP, PBISHOP, LANCE }};
    for (int s=0; s<((d == 0) ? 5 : 4); ++s) {
      const Ptype self = self_list[s];
      const Direction direction = makeDirection(self);
      for (int t=PTYPE_PIECE_MIN; t<= PTYPE_MAX; ++t) {
	push_back(new PatternLong2(direction, self, LongTarget2(static_cast<Ptype>(t), true)));
	push_back(new PatternLong2(direction, self, LongTarget2(static_cast<Ptype>(t), false)));
      }
      push_back(new PatternLong2(direction, self, LongTarget2(PTYPE_EDGE, true)));
    }
  }

  Direction makeDirection(Ptype ptype) const 
  {
    return (unpromote(ptype) == BISHOP) ? bishop_direction4[direction_id] : rook_direction4[direction_id];
  }
  void show(std::ostream& os, int name_width, const range_t& range, 
	    const vector<double>& weights) const
  {
    showTopN(os, name_width, range, weights, 3);
  }
  int findMatch(const NumEffectState& state, Move m, const RatingEnv& env) const;
};

int PatternLongGroup2::findMatch(const NumEffectState& state, Move move, const RatingEnv& env) const
{  
  const size_t unit = (PTYPE_MAX+1-PTYPE_PIECE_MIN)*2+1;
  const Ptype self = move.ptype();
  int base = 0;
  switch (self) {
  case ROOK:
    break;
  case PROOK:
    base += unit; break;
  case BISHOP:
    base += unit*2; break;
  case PBISHOP:
    base += unit*3; break;
  case LANCE:
    if (direction_id != 0)
      return -1;
    base += unit*4; break;
  default:
    return -1;
  }
  const Direction direction = makeDirection(self);
  const Piece p = PatternLong2::find(state, move, direction);

  int index = base;
  if (! p.isPiece()) {
    index += unit - 1;
  } else {
    assert(p.isPiece());
    index += (p.ptype()-PTYPE_PIECE_MIN)*2;
    index += (p.owner() != move.player());
  }
  assert((*this)[index].match(state, move, env));
  return index;
}


/* ------------------------------------------------------------------------- */

class BradleyTerry
{
  boost::ptr_vector<Group> groups;
  vector<Feature*> features;	// acquaintance
  vector<double> weights;
  vector<range_t> range;
public:
  BradleyTerry();
  void iterate();
  void verify() const;
  void verify(NumEffectState& state, const vector<Move>& moves,
	      stat::Average& order, stat::Histogram& hist) const;

  int makeRate(const NumEffectState& state, 
	       const RatingEnv& env, Move move) const
  {
    int sum = 0;
    for (size_t j=0; j<groups.size(); ++j) {
      int found = groups[j].findMatch(state, move, env);
      if (found < 0)
	continue;
      found += this->range[j].first;
      sum += 400*log10(weights[found]);
    }
    return sum;
  }
  const range_t makeRange(size_t group) const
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
  bool addPosition(size_t g, const NumEffectState& state, 
		   const RatingEnv& env, Move selected,
		   valarray_t& wins, std::valarray<long double>& denominator) const;  

  class Thread;
  friend class Thread;
  void accumulate(size_t g, size_t first, size_t last, valarray_t& wins, std::valarray<long double>& denominator) const;

  void generate(const NumEffectState& state, const RatingEnv& env,
		MoveLogProbVector& out) const;
};

BradleyTerry::BradleyTerry()
{
  add(new TakeBackGroup());
  add(new CaptureGroup());
  add(new ContinueCapture());
  add(new Karanari());
  add(new RookDefense());
  add(new CheckGroup());
  add(new CheckmateIfCapture());
  add(new SendOff());
  add(new FromEffectGroup());
  add(new PtypeAttackedGroup());
  add(new ToSupported());
  add(new ShadowEffectGroup());
  add(new BlockGroup());
  add(new Open());

  add(new RelativeKingXGroup(true));
  add(new RelativeKingYGroup(true));
  add(new RelativeKingXGroup(false));
  add(new RelativeKingYGroup(false));
  add(new PositionXGroup());
  add(new PositionYGroup());
  
  add(new PatternGroup(U));
  add(new PatternGroup(UL));
  add(new PatternGroup(UR));
  add(new PatternGroup(L));
  add(new PatternGroup(R));
  add(new PatternGroup(D));
  add(new PatternGroup(DL));
  add(new PatternGroup(DR));

  add(new PatternGroup(UUL));
  add(new PatternGroup(UUR));

  add(new PatternLongGroup(0));
  add(new PatternLongGroup(1));
  add(new PatternLongGroup(2));
  add(new PatternLongGroup(3));

  add(new PatternLongGroup2(0));
  add(new PatternLongGroup2(1));
  add(new PatternLongGroup2(2));
  add(new PatternLongGroup2(3));

  // 
  weights.resize(features.size(), 1.0);
  assert(weights.size() == features.size());
  range.resize(groups.size());
  for (size_t i=0; i<groups.size(); ++i)
    range[i] = makeRange(i);
  
  for (size_t i=0; i<groups.size(); ++i)
    groups[i].load(input_directory, range[i], weights);
}

bool BradleyTerry::addPosition(size_t g, const NumEffectState& state, 
			   const RatingEnv& env, Move selected,
			   valarray_t& wins, std::valarray<long double>& denominator) const
{
  MoveVector moves;
  LegalMoves::generate(state, moves);
  if (! moves.isMember(selected))
    return false;			// checkmate or illegal move
  
  const range_t range = this->range[g];
  {
    int found = groups[g].findMatch(state, selected, env);
    if (found >= 0)
      ++wins[found+range.first];
  }
  valarray_t sum_c(0.0, range.second-range.first);
  long double sum_e = 0.0;
  for (size_t i=0; i<moves.size(); ++i) {
    Move m = moves[i];
    double product = 1.0;
    int count = 0;
    int match_id = -1;
    for (size_t j=0; j<groups.size(); ++j) {
      int found = groups[j].findMatch(state, m, env);
      if (found < 0)
	continue;
      found += this->range[j].first;
      product *= weights[found];
      ++count;
      if (j == g) {
	assert(range.first <= found && found < range.second);
	match_id = found;
      }
    }
    assert(count);
    sum_e += product;
    if (match_id >= 0)
      sum_c[match_id-range.first] += product / weights[match_id];
  }
  assert(sum_e > 0);
  for (int f=range.first; f<range.second; ++f)
    denominator[f] += sum_c[f-range.first]/sum_e;
  return true;
}

struct BradleyTerry::Thread
{
  const BradleyTerry *features;
  size_t target;
  size_t first, last;
  valarray_t *wins;
  std::valarray<long double> *denominator;
  Thread(const BradleyTerry *a, size_t t, size_t f, size_t l, valarray_t *w, std::valarray<long double> *d)
    : features(a), target(t), first(f), last(l), wins(w), denominator(d)
  {
  }
  void operator()()
  {
    features->accumulate(target, first, last, *wins, *denominator);
  }
};

void BradleyTerry::accumulate(size_t g, size_t first, size_t last, valarray_t& wins, std::valarray<long double>& denominator) const
{
  assert(wins.size() == features.size());

  KisenFile kisen_file(kisen_filename.c_str());
  for (size_t i=first; i<last; i++) {
    if ((i % 4000) == 0)
      std::cerr << ".";
    NumEffectState state(kisen_file.getInitialState());
    RatingEnv env;
    const vector<Move> moves=kisen_file.getMoves(i+kisen_start);
    for (size_t j=0; j<moves.size(); j++) {
      if (j<2)
	goto next;
      const Player turn = state.getTurn();
      if (! EffectUtil::isKingInCheck(turn, state)
	  && ImmediateCheckmate::hasCheckmateMove(turn, state))
	break;
      if (! addPosition(g, state, env, moves[j], wins, denominator))
	break;
    next:
      ApplyMoveOfTurn::doMove(state, moves[j]);
      env.history.push(moves[j]);
      env.sendoffs.clear();
      const Position king_position = state.getKingPosition(alt(state.getTurn()));
      effect_util::SendOffPosition::find(state.getTurn(), state, king_position, 
					 env.sendoffs);
    }
  }
}

void BradleyTerry::update(size_t g)
{
  std::valarray<valarray_t> wins(valarray_t(0.0, features.size()), num_cpus);
  std::valarray<std::valarray<long double> > denominator(std::valarray<long double>(0.0, features.size()), num_cpus);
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

  const range_t range = this->range[g];
  for (int f=range.first; f<range.second; ++f) {
    double sum_win = 1.0;
    long double sum_denom = (1.0 / (weights[f] + 1.0)) * 2;	// prior 1 win, 1 loss
    for (size_t i=0; i<num_cpus; ++i) {
      sum_win += wins[i][f];
      sum_denom += denominator[i][f];
    }
#ifdef DEBUG
    std::cerr << "  " << std::setw(14) << features[f]->name() 
	      << " " << weights[f] << " => " << sum_win/sum_denom
	      << "  " << sum_wins << " / " << sum_denom
	      << "  " << 400*log10(sum_win/sum_denom) << "\n";
#endif
    // update
    if (sum_denom)
      weights[f] = sum_win/sum_denom;
    assert(! std::isinf(weights[f]));
    assert(! std::isnan(weights[f]));
  }
  std::cerr << std::setprecision(3);
  groups[g].show(std::cerr, 12, range, weights);
}

void BradleyTerry::iterate()
{
  for (int j=0; j<16; ++j) {
    std::cerr << "\nnew iteration " << j << "\n";
    for (size_t i=0; i<groups.size(); ++i) {
      update(i);
      groups[i].saveResult(output_directory, range[i], weights);
    }
  }
}

void BradleyTerry::generate(const NumEffectState& state, const RatingEnv& env,
			MoveLogProbVector& out) const
{
  MoveVector moves;
  LegalMoves::generate(state, moves);
  for (size_t i=0; i<moves.size(); ++i) {
    out.push_back(MoveLogProb(moves[i], makeRate(state, env, moves[i])));
  }
  out.sortByProbabilityReverse();
}

void BradleyTerry::verify(NumEffectState& state, const vector<Move>& moves,
		      stat::Average& order, stat::Histogram& order_hist) const
{
  RatingEnv env;
  for (size_t j=0; j<moves.size(); j++) {
    const Player turn = state.getTurn();
    if (moves.size() > 10 && j<2)
      goto next;
    if (! EffectUtil::isKingInCheck(turn, state)
	&& ImmediateCheckmate::hasCheckmateMove(turn, state))
      break;
      
    {
      MoveLogProbVector my_moves;
      generate(state, env, my_moves);
      const MoveLogProb *p = my_moves.find(moves[j]);
      if (! p)
	break;
      int cur_order = p - &*my_moves.begin();
      order.add(cur_order);
      order_hist.add(cur_order);
      if (verbose > 2 || verbose > 1 && cur_order > 10 && j > 40 || cur_order > 1000) {
	std::cerr << j << " th move\n" << state << "selected " << moves[j] << " order " << cur_order << "\n";
	double total = 0.0;
	for (size_t i=0; i<my_moves.size(); ++i) 
	  total += exp(my_moves[i].getLogProb()/400.0*log(10));
	for (size_t i=0; i<my_moves.size(); ++i) {
	  const double prob = exp(my_moves[i].getLogProb()/400.0*log(10)) / total;
	  std::cerr << my_moves[i].getMove() << " rate " << my_moves[i].getLogProb() 
		    << " prob " << prob*100.0 << " rp " << -100*log(prob)/log(2) << "\n";
	}
      }
    }
  next:
    ApplyMoveOfTurn::doMove(state, moves[j]);
    env.history.push(moves[j]);
    env.sendoffs.clear();
    const Position king_position = state.getKingPosition(alt(state.getTurn()));
    effect_util::SendOffPosition::find(state.getTurn(), state, king_position, 
				       env.sendoffs);
  }
}

void BradleyTerry::verify() const
{
  std::cerr << std::setprecision(3);
  stat::Average order;
  stat::Histogram order_hist(10,10);
  if (! csa_filename.empty()) {
    record::csa::CsaFile csa(csa_filename);
    NumEffectState state(csa.getInitialState());
    const vector<Move> moves = csa.getRecord().getMoves();
    verify(state, moves, order, order_hist);
  }
  else {
    KisenFile kisen_file(kisen_filename.c_str());
    if (num_records==0)
      num_records=kisen_file.size();
    for (size_t i=0; i<num_records; i++) {
      NumEffectState state(kisen_file.getInitialState());
      const vector<Move> moves=kisen_file.getMoves(i+kisen_start);
      verify(state, moves, order, order_hist);
    }
  }
  std::cerr << order.getAverage() << "\n";
  order_hist.show(std::cerr);
}


void analyze()
{
  BradleyTerry f;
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
