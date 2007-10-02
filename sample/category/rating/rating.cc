/* rating.cc
 */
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

#include <boost/ptr_container/ptr_vector.hpp>
#include <boost/program_options.hpp>
#include <algorithm>
#include <string>
#include <iostream>
#include <iomanip>
#include <cmath>
using namespace osl;

namespace po = boost::program_options;

// http://remi.coulom.free.fr/Amsterdam2007/

void analyze();

size_t num_records;
std::string kisen_filename;
int verbose;
std::string output_filename, input_filename;
bool verify;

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

class Features
{
  boost::ptr_vector<Feature> features;
  vector<double> weights;
public:
  Features()
  {
    features.push_back(new TakeBack());
    features.push_back(new TakeBack2());
    features.push_back(new Capture(1001,999999));
    features.push_back(new Capture(601,1001));
    features.push_back(new Capture(201,601));
    features.push_back(new Capture(1,201));
    features.push_back(new Capture(0,1));
    features.push_back(new Capture(-400,0));
    features.push_back(new Capture(-800,-400));
    features.push_back(new Capture(-999999,-800));
    features.push_back(new ContinueCapture());
    features.push_back(new DirectCheck());
    features.push_back(new OpenCheck());
    features.push_back(new Attacked());
    features.push_back(new Supported());
    features.push_back(new ToSupported());
    features.push_back(new Block());
    features.push_back(new Open());
    features.push_back(new Drop());
    features.push_back(new Soppo(2,6));
    features.push_back(new Soppo(6,10));
    features.push_back(new Soppo(10,18));
    features.push_back(new Tataki());
    features.push_back(new PawnAttack());

    weights.resize(features.size(), 1.0);
    std::ifstream is(input_filename.c_str());
    for (size_t i=0; is && i<features.size(); ++i)
      is >> weights[i];
  }
  void naiveIterate();
  void verify() const;

  int makeRate(const NumEffectState& state, 
	       const MoveStack& history, Move move) const
  {
    int sum = 0;
    for (size_t i=0; i<features.size(); ++i) {
      if (features[i].match(state, move, history))
	sum += 400*log10(weights[i]);
    }
    return sum;
  }
private:
  void update(size_t f);
  void update(size_t f, const NumEffectState& state, 
	      const MoveStack& history, Move selected,
	      double& wins, double& denominator);  

  void generate(const NumEffectState& state, const MoveStack& history,
		MoveLogProbVector& out) const;
};

void Features::update(size_t f, const NumEffectState& state, 
		      const MoveStack& history, Move selected,
		      double& wins, double& denominator)
{
  if (features[f].match(state, selected, history))
    ++wins;

  MoveVector moves;
  LegalMoves::generate(state, moves);
  double sum_c = 0.0, sum_e = 0.0;
  for (size_t i=0; i<moves.size(); ++i) {
    Move m = moves[i];
    double product = 1.0;
    int count = 0;
    bool match_f = false;
    for (size_t j=0; j<features.size(); ++j) {
      if (features[j].match(state, m, history)) {
	product *= weights[j];
	++count;
	if (j == f)
	  match_f = true;
      }
    }
    assert(count);
    sum_e += product;
    if (match_f)
      sum_c += product / weights[f];
  }
  assert(sum_e > 0);
  denominator += sum_c/sum_e;
}

void Features::update(size_t f)
{
  double wins = 0;
  double denominator = 0.0;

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
      update(f, state, history, moves[j], wins, denominator);
    next:
      ApplyMoveOfTurn::doMove(state, moves[j]);
      history.push(moves[j]);
    }
  }

  std::cerr << "  " << std::setw(14) << features[f].name() 
#if 0
	    << " " << weights[f] << " => " << wins/denominator 
#endif
	    << "  " << 400*log10(wins/denominator) << "\n";
  if (denominator)
    weights[f] = wins/denominator;
}

void Features::naiveIterate()
{
  for (int j=0; j<16; ++j) {
    std::cerr << "new iteration " << j << "\n";
    for (size_t i=0; i<features.size(); ++i) {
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
    f.naiveIterate();
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
