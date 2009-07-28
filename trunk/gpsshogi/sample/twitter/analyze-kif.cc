/* analyze-kif.cc
 */
#include "gpsshogi/revision.h"
#include "osl/game_playing/alphaBetaPlayer.h"
#include "osl/game_playing/gameState.h"
#include "osl/checkmate/dualDfpn.h"
#include "osl/eval/ml/openMidEndingEval.h"
#include "osl/record/kakinoki.h"
#include "osl/record/record.h"
#include "osl/record/ki2.h"
#include "osl/record/psn.h"
#include "osl/apply_move/applyMove.h"
#include "osl/misc/iconvConvert.h"
#include <boost/program_options.hpp>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>

namespace po = boost::program_options;
using namespace osl;

void analyze(const NumEffectState& state, const vector<Move>& moves);
void analyze_root(const NumEffectState& state, const vector<Move>& moves);
size_t move_number;
int seconds, min_seconds;
bool root_info;
int main(int argc, char **argv)
{
  po::options_description options;
  std::string filename;
  options.add_options()
    ("filename,f", po::value<std::string>(&filename),
     "specify .kif or .ki2 file to be analyzed")
    ("moves,m", po::value<size_t>(&move_number),
     "specify move number")
    ("seconds,S",
     po::value<int>(&seconds)->default_value(300),
     "seconds for search")
    ("min-seconds",
     po::value<int>(&min_seconds)->default_value(45),
     "minimum seconds for search")
    ("root-info,i",
     po::value<bool>(&root_info)->default_value(false),
     "analyze characteristics of root position and the previous move (do not search best move)")
    ("version", "Show revision number")
    ("help,h", "Show help message");
  po::variables_map vm;
  try
  {
    po::store(po::parse_command_line(argc, argv, options), vm);
    po::notify(vm);
    if (vm.count("help")) {
      std::cerr << "Usage: " << argv[0] << " [options] files" << std::endl;
      std::cout << options << std::endl;
      return 1;
    }
    if (vm.count("version")) {
      std::cout << gpsshogi::gpsshogi_revision << std::endl;
      return 0;
    }
    min_seconds = std::min(min_seconds, seconds);
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << options << std::endl;
    return 1;
  }
  if (filename.empty())
    return 1;
  vector<Move> moves;
  NumEffectState state;
  try 
  {
    if (filename.find(".kif") == filename.size()-4) 
    {
      KakinokiFile file(filename);
      moves = file.getRecord().getMoves();
      state = file.getRecord().getInitialState();
    } 
    else if (filename.find(".ki2") == filename.size()-4) 
    {
      Ki2File file(filename);
      moves = file.getRecord().getMoves();
      state = file.getRecord().getInitialState();
    }
  }
  catch (KakinokiIOError&) 
  {
    return 1;
  }
  if (move_number > moves.size())
    return 2;
  for (size_t i=0; i<move_number; ++i) {
    if (! state.isValidMove(moves[i]))
      return 2;
    ApplyMoveOfTurn::doMove(state, moves[i]);
  }
  eval::ml::OpenMidEndingEval::setUp();
  progress::ml::NewProgress::setUp();
  
  if (root_info)
    analyze_root(state, moves);
  else
    analyze(state, moves);
  return 0;
}

void analyze(const NumEffectState& src, const vector<Move>& moves)
{
  std::cerr << src;
  game_playing::AlphaBeta2OpenMidEndingEvalPlayer player;
  player.setNextIterationCoefficient(2.0);
  player.setVerbose(2);
  if (osl::OslConfig::isMemoryLimitEffective()) 
  {
    player.setTableLimit(std::numeric_limits<size_t>::max(), 200);
    player.setTotalCheckmateLimit(std::numeric_limits<size_t>::max());
    player.setNodeLimit(std::numeric_limits<size_t>::max());
  }
  else 
  {
    player.setTableLimit(3000000, 200);
  }
  player.setDepthLimit(1800, 400, 200);

  game_playing::GameState state(src);
  const int sec = (moves.size() == move_number) ? seconds : min_seconds;
  search::TimeAssigned time(MilliSeconds::Interval(sec*1000));

  const MilliSeconds start_time = MilliSeconds::now();
  MoveWithComment move = player.searchWithSecondsForThisMove(state, time);
  const MilliSeconds finish_time = MilliSeconds::now();
  const double consumed = (finish_time - start_time).toSeconds();

  std::ostringstream ret, ret_en;
  ret << "[(" << move_number << ") ";
  ret_en << "[(" << move_number << ") ";
  NumEffectState s;
  if (move_number) 
  {
    for (size_t i=0; i<move_number-1; ++i)
      ApplyMoveOfTurn::doMove(s, moves[i]);
    ret << record::ki2::show(moves[move_number-1], s) << "]\n";
    ret_en << record::psn::showXP(moves[move_number-1]) << "]\n";
    ApplyMoveOfTurn::doMove(s, moves[move_number-1]);
  }
  ret << "  " << move.value;
  ret_en << "  " << move.value;
  if (move.move.isNormal())
  {
    ret << ' ' << record::ki2::show(move.move, s, move_number ? moves[move_number-1] : Move());
    ret_en << ' ' << record::psn::showXP(move.move);
    ApplyMoveOfTurn::doMove(s, move.move);      
    for (size_t i=0; i<move.moves.size(); ++i) {
      ret << record::ki2::show(move.moves[i], s, i ? move.moves[i-1] : move.move);
      ret_en << ' ' << record::psn::showXP(move.moves[i]);
      ApplyMoveOfTurn::doMove(s, move.moves[i]);      
    }
  }
  ret << " (" << consumed << " sec)";
  ret_en << " (" << consumed << " sec)";
  // japanese
  std::string utf8 = misc::IconvConvert::convert("EUC-JP", "UTF-8", ret.str());
  std::ostringstream outfile;
  outfile << "analyses" << std::setw(3) << std::setfill('0') << move_number << ".txt";
  std::ofstream os(outfile.str().c_str());
  os << utf8;
  // english
  std::ostringstream outfile_en;
  outfile_en << "analyses" << std::setw(3) << std::setfill('0') << move_number << "-en.txt";
  std::ofstream os_en(outfile_en.str().c_str());
  os_en << ret_en.str();
}

void analyze_root(const NumEffectState& src, const vector<Move>& moves)
{
  std::ostringstream ret, ret_en;
  ret << "[(" << move_number << ") ";
  ret_en << "[(" << move_number << ") ";
  NumEffectState s;
  if (move_number) 
  {
    for (size_t i=0; i<move_number-1; ++i)
      ApplyMoveOfTurn::doMove(s, moves[i]);
    ret << record::ki2::show(moves[move_number-1], s) << "]\n";
    ret_en << record::psn::showXP(moves[move_number-1]) << "]\n";
    ApplyMoveOfTurn::doMove(s, moves[move_number-1]);
  }

  assert(s == src);
  if (s.inCheck())
    return;

  DualDfpn dfpn;
  s.changeTurn();
  Move threatmate_move;
  const bool threatmate
    = dfpn.isWinningState(1000000, s, HashKey(s), PathEncoding(s.getTurn()),
			  threatmate_move, Move::PASS(alt(s.getTurn())));
  if (! threatmate)
    return;

  ret << record::ki2::show(threatmate_move, s) << "(以下)の詰めろ";
  ret_en << "threatmate (" << record::psn::showXP(threatmate_move) << ")";

  // japanese
  std::string utf8 = misc::IconvConvert::convert("EUC-JP", "UTF-8", ret.str());
  std::ostringstream outfile;
  outfile << "info" << std::setw(3) << std::setfill('0') << move_number << ".txt";
  std::ofstream os(outfile.str().c_str());
  os << utf8;
  // english
  std::ostringstream outfile_en;
  outfile_en << "info" << std::setw(3) << std::setfill('0') << move_number << "-en.txt";
  std::ofstream os_en(outfile_en.str().c_str());
  os_en << ret_en.str();
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
