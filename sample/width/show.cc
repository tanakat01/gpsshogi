/* show.cc
 */
#include "osl/eval/progressEval.h"
#include "osl/eval/pieceEval.h"
#include "osl/search/fixedEval.h"
#include "osl/search/sortCaptureMoves.h"
#include "osl/checkmate/immediateCheckmate.h"
#include "osl/category/defense.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/effect_util/virtualPin.h"
#include "osl/effect_util/additionalEffect.h"
#include "osl/effect_util/shadowEffect.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/move_generator/capture_.h"
#include "osl/move_generator/promote_.h"
#include "osl/move_action/store.h"
#include "osl/move_classifier/openCheck.h"
#include "osl/move_classifier/safeMove.h"
#include "osl/move_classifier/moveAdaptor.h"
#include "osl/record/kisen.h"
#include "osl/apply_move/applyMove.h"
#include "osl/apply_move/doUndoMoveLock.h"
#include "osl/container/moveVector.h"
#include "osl/stl/vector.h"
#include "osl/stat/average.h"
#include <boost/program_options.hpp>
#include <string>
#include <iostream>

namespace po = boost::program_options;
using namespace osl;
using namespace osl::move_action;
using namespace osl::move_generator;
using namespace osl::move_classifier;
using namespace osl::category;

// d=0 good capture で100% todo: highest capture で十分?
// 両あたり、defense 用に EffectUtil::forEachEffectOfPtypeO あたりで効きを全部
// beta=inftyだと大変?

size_t num_records;
std::string kisen_file_name;
int depth, verbose;
bool all_moves;

void analyze();

// typedef osl::eval::ProgressEval eval_t;
typedef osl::eval::PieceEval eval_t;

int main(int argc, char **argv)
{
  po::options_description options("all_options");
  options.add_options()
    ("num-records,n",
     po::value<size_t>(&num_records)->default_value(0),
     "number of records to be analyzed (all if 0)")
    ("kisen-file,k",
     po::value<std::string>(&kisen_file_name)->default_value("../../data/kisen/01.kif"),
     "filename for records to be analyzed")
    ("depth,d",
     po::value<int>(&depth)->default_value(0),
     "search depth")
    ("verbose,v",
     po::value<int>(&verbose)->default_value(1),
     "search depth")
    ("all-moves,a",
     po::value<bool>(&all_moves)->default_value(false),
     "generate all moves instead of heuristic selection")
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
  eval::ProgressEval::setUp();
  analyze();
}

int countDeffenseEffect(const NumEffectState& state, Position target) 
{
  const Player turn = state.getTurn();
  int result = state.countEffect(alt(turn), target);
  if (VirtualPin::find(state, alt(turn), target)) {
    --result;
  }
  return result;
}

class MoveGenerator
{
  bool generate_all;
public:
  MoveGenerator() : generate_all(false)
  {
  }

  static bool goodCapture(const NumEffectState& state, Move m)
  {
    if (m.capturePtype() == PTYPE_EMPTY && ! m.isPromote())
      return false;
    if (PieceEval::computeDiffAfterMoveForRP(state, m) >= 0)
      return true;
    const Player turn = m.player();
    const Position to = m.to();
    const int attack = state.countEffect(turn, to)
      + (m.isDrop() ? 1 : 0)
      + AdditionalEffect::count2(state, to, turn)
      + ShadowEffect::count2(state, to, turn);
    const int defense = countDeffenseEffect(state, to);
    if (attack > defense)
      return true;
    using namespace move_classifier;
    return PlayerMoveAdaptor<OpenCheck>::isMember(state, m);
  }
  static bool escape(const NumEffectState& state, Move m) 
  {
    if (! m.isDrop() && state.countEffect(alt(m.player()), m.from()))
      return true;
    CategoryEnv env(&state, 1000, 0);
    return AddSupport::getIndexIf(env, m, 0).first
      || AntiPromotion::isInCategory(env, m);
  }

  void setGenerateAll(bool a=true) { generate_all = a; }
  static void cleanUp(const NumEffectState& state, const MoveVector& src, 
		      MoveVector& dst)
  {
    using namespace move_classifier;
    for (size_t i=0; i<src.size(); ++i)
      if (ConditionAdaptor<SafeMove>::isMember(state, src[i]))
	dst.push_back(src[i]);
  }
  void depth0(Player turn, const NumEffectState& state, Position last_to, MoveVector& moves) const
  {
    MoveVector out;
    Store store(out);
    GenerateCapture::generate(turn, state, last_to, store);
    cleanUp(state, out, moves);
  }
  void depth1(Player turn, const NumEffectState& state, MoveVector& moves) const
  {
    MoveVector out;
    Store store(out);
    for (int i=0; i<Piece::SIZE; ++i) {
      const Piece p = state.getPieceOf(i);
      if (! p.isOnBoardByOwner(alt(turn)))
	continue;
      GenerateCapture::generate(turn, state, p.position(), store);
    }
    GeneratePromote<true>::generate(turn, state, store);
    for (size_t i=0; i<out.size(); ++i)
      if (goodCapture(state, out[i])
	  && ConditionAdaptor<SafeMove>::isMember(state, out[i]))
	moves.push_back(out[i]);
  }
  void generate(int depth, const NumEffectState& state, Position last_to,
		MoveVector& moves) const
  {
    const Player turn = state.getTurn();
    if (! EffectUtil::isKingInCheck(turn, state)) {
      if (depth <= 0) {
	depth0(turn, state, last_to, moves);
	search::SortCaptureMoves::sortByTakeBack(state, moves);
	return;
      }
      if (depth == 1 && !generate_all) {
	depth1(turn, state, moves);
	search::SortCaptureMoves::sortByTakeBack(state, moves);	
	return;
      }
#if 0
      if (depth == 2 && !generate_all) {
	depth1(turn, state, moves);
	depth2(turn, state, moves);
	search::SortCaptureMoves::sortByTakeBack(state, moves);	
	return;
      }
#endif
    }
    LegalMoves::generate(state, moves);
    search::SortCaptureMoves::sortByTakeBack(state, moves);
  }
};

Move global_threat;
size_t search_nodes = 0;
int searchAb(MoveGenerator& mg, 
	     int depth, int alpha, int beta, NumEffectState& state, const eval_t& eval,
	     Move last_move, Move& best_move)
{
  ++search_nodes;
  const Player turn = state.getTurn();
  best_move = Move::PASS(turn);
  if (depth <= 0 && !last_move.isNormal())
    return eval.value();

  if (depth <= 1)
    alpha = eval::max(turn, alpha, eval.value());

  MoveVector moves;
  mg.generate(depth, state, last_move.to(), moves);
  {
    MoveVector::iterator p = std::find(moves.begin(), moves.end(), global_threat);
    if (p != moves.end()) {
      std::rotate(moves.begin(), p, p+1);
    }
  }
  for (size_t i=0; i<moves.size(); ++i) {
    if (depth <= 0)
      assert(moves[i].to() == last_move.to() || EffectUtil::isKingInCheck(turn, state));
    eval_t new_eval(eval);
    DoUndoMoveLock lock(state, moves[i]);
    new_eval.update(state, moves[i]);
    Move dummy;
    const int value = searchAb(mg, depth-1, beta, alpha, state, new_eval, moves[i], dummy);
    if (eval::betterThan(turn, value, alpha)) {
      best_move = moves[i];
      if (eval::betterThan(turn, value, beta)) 
	return value;
      alpha = value;
    }
  }
  return alpha;
}

int searchNull(MoveGenerator& mg,
	       int depth, int threshold, NumEffectState& state, const eval_t& eval,
	       Move last_move, Move& best_move)
{
  ++search_nodes;
  const Player turn = state.getTurn();
  best_move = Move::PASS(turn);
  if (depth <= 0 && !last_move.isNormal())
    return eval.value();
  
  MoveVector moves;
  mg.generate(depth, state, last_move.to(), moves);
  {
    MoveVector::iterator p = std::find(moves.begin(), moves.end(), global_threat);
    if (p != moves.end()) {
      std::rotate(moves.begin(), p, p+1);
    }
  }
  int result = (depth <= 0 ? eval.value() : osl::search::FixedEval::minusInfty(turn));
  for (size_t i=0; i<moves.size(); ++i) {
    if (depth <= 0)
      assert(moves[i].to() == last_move.to() || EffectUtil::isKingInCheck(turn, state));

    eval_t new_eval(eval);
    DoUndoMoveLock lock(state, moves[i]);
    new_eval.update(state, moves[i]);
    Move dummy;
    const int value = searchNull(mg, depth-1, threshold, state, new_eval, moves[i], dummy);
    if (eval::betterThan(turn, value, result)) {
      best_move = moves[i];
      if (eval::betterThan(turn, value, threshold)) 
	return value;
      result = value;
    }
  }
  return result;
}

struct Result
{
  Move move, pv;
  int value;
  Result() : value(0) {}
  Result(Move m, int v, Move p) : move(m), pv(p), value(v)
  {
  }
};

stat::Average all, good_capture, escape, others;
void analyze(NumEffectState& state, const eval_t& eval)
{
  const Player turn = state.getTurn();
  if (EffectUtil::isKingInCheck(turn, state)) // XXX depth?
    return;

  MoveGenerator mg;
  mg.setGenerateAll(all_moves);

  Move threat;
  const int infty = -search::FixedEval::minusInfty(turn);
  state.changeTurn();
  const int base = searchAb(mg, depth, infty, -infty, state, eval, Move::PASS(turn), threat);
  state.changeTurn();
  global_threat = threat;

  MoveVector moves;
  mg.generate(depth+1, state, Move::PASS(turn).to(), moves);

  typedef vector<Result> vector_t;
  vector_t good_moves;
  int alpha = base, beta = infty;
  for (size_t i=0; i<moves.size(); ++i) {
    eval_t new_eval(eval);
    DoUndoMoveLock lock(state, moves[i]);
    new_eval.update(state, moves[i]);
    Move pv;
    const int value = searchAb(mg, depth, beta, alpha, state, new_eval, moves[i], pv);
    if (eval::betterThan(turn, value, alpha)) {
      good_moves.push_back(Result(moves[i], value, pv));
      alpha = value;
    }
  }
  int all_here = 0, good_capture_here = 0, escape_here = 0, others_here = 0;
  if (! good_moves.empty()) {
    if (verbose > 1) {
      std::cout << state;
      std::cout << "base value " << base << " " << threat << "\n";
    }
    for (size_t i=0; i<good_moves.size(); ++i) {
      if (verbose > 1)
	std::cout << good_moves[i].move << " " << good_moves[i].value << " " << good_moves[i].pv << "\n";
    }
    const Move best_move = good_moves.back().move;
    ++all_here;
    if (mg.goodCapture(state, best_move))
      ++good_capture_here;
    else if (mg.escape(state, best_move))
      ++escape_here;
    else {
      if (verbose) {
	std::cerr << state << best_move << " " << alpha << " rp "
		  << PieceEval::computeDiffAfterMoveForRP(state, best_move) 
		  << " threat " << threat << " " << base << "\n";
      } 
      ++others_here;
    }
  }
  all.add(all_here);
  good_capture.add(good_capture_here);
  escape.add(escape_here);
  others.add(others_here);
}

void analyze()
{
  KisenFile kisen_file(kisen_file_name.c_str());
  if (num_records==0)
    num_records=kisen_file.size();
  for (size_t i=0; i<num_records; i++) {
    NumEffectState state(kisen_file.getInitialState());
    eval_t eval(state);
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
      analyze(state, eval);
    next:
      ApplyMoveOfTurn::doMove(state, moves[j]);
      eval.update(state, moves[j]);
    }
  }

  //
  std::cout << "All " << all.getAverage() << "\n";
  std::cout << "Good capture " << good_capture.getAverage() << "\n";
  std::cout << "Escape " << escape.getAverage() << "\n";
  std::cout << "Others " << others.getAverage() << "\n";
  std::cout << "#search nodes " << search_nodes << "\n";
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
