/* pv.cc
 */
#include "quiesce.h"
#include "eval/eval.h"
#include "osl/record/kisen.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/apply_move/doUndoMoveLock.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/record/csaRecord.h"
#include "osl/misc/perfmon.h"
#include <boost/program_options.hpp>
#include <boost/scoped_ptr.hpp>
#include <iostream>

namespace po = boost::program_options;
using namespace osl;
using namespace gpsshogi;
boost::scoped_ptr<gpsshogi::Eval> my_eval;
std::string eval_type, kisen_filename, csa_filename;
size_t record_id, position_id, move_id;
bool all_move = false; // true;

int main(int argc, char **argv)
{
  po::options_description options("all_options");

  options.add_options()
    ("record,r",
     po::value<size_t>(&record_id)->default_value(0),
     "record-id")
    ("position,p",
     po::value<size_t>(&position_id)->default_value(0),
     "position-id")
    ("move,m",
     po::value<size_t>(&move_id)->default_value(0),
     "move-id")
    ("kisen-file,k",
     po::value<std::string>(&kisen_filename)->default_value("../../../data/kisen/01.kif"),
     "filename for records to be analyzed")
    ("csa-file,f",
     po::value<std::string>(&csa_filename)->default_value(""),
     "csa filename to be analyzed")
    ("eval,e",
     po::value<std::string>(&eval_type)->default_value(std::string("piece")),
     "evaluation function (king or piece)")
    ("help", "produce help message")
    ;

  po::variables_map vm;
  try
  {
    po::store(po::parse_command_line(argc, argv, options), vm);
    po::notify(vm);
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << options << std::endl;
    return 1;
  }
  if (vm.count("help")) {
    std::cerr << options << std::endl;
    return 0;
  }

  if (eval_type == "piece") {
    my_eval.reset(new gpsshogi::PieceEval());
  }
  else if (eval_type == "rich0") {
    my_eval.reset(new gpsshogi::RichEval(0));
  }
  else if (eval_type == "rich1") {
    my_eval.reset(new gpsshogi::RichEval(1));
  }
  else if (eval_type == "frich0") {
    my_eval.reset(new gpsshogi::RichEval(0, true));
  }
  else if (eval_type == "frich1") {
    my_eval.reset(new gpsshogi::RichEval(1, true));
  }
  else if (eval_type == "frich2") {
    my_eval.reset(new gpsshogi::RichEval(2, true));
  }
  else if (eval_type == "progress") {
    my_eval.reset(new gpsshogi::ProgressEval());
  }
  else {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }

  if (csa_filename != "") {
    CsaFile file(csa_filename);
    const vector<osl::Move> moves = file.getRecord().getMoves();
    NumEffectState state(file.getInitialState());
    MoveVector pv;
    std::cerr << state << "\n";
    int value;
    Quiesce quiesce(my_eval.get(), 1, 4); 
    {
      quiesce.quiesce(state, value, pv, -1000, 1000);
      std::cerr << pv << value << "\n";
    }
    return 0;
  }

  KisenFile kisen_file(kisen_filename.c_str());
  NumEffectState state(kisen_file.getInitialState());
  const vector<Move> moves=kisen_file.getMoves(record_id);
  Quiesce quiesce(my_eval.get(), 5, 8); 
  for (size_t j=0; j<position_id; j++) {
    const Position opponent_king 
      = state.getKingPosition(alt(state.getTurn()));
#ifndef NDEBUG
    const Player turn = state.getTurn();
#endif
    assert(! state.hasEffectBy(turn, opponent_king));
    ApplyMoveOfTurn::doMove(state, moves[j]);
  }
  size_t consumed = 0;
  Move next_move = moves[position_id];
  {
    MoveVector pv;
    MoveVector moves;
    LegalMoves::generate(state, moves);

    std::cerr << state << next_move << "\n";
    int best_value;
    {
      DoUndoMoveLock l(state, next_move);
      misc::PerfMon clock;
      quiesce.quiesce(state, best_value, pv);
      consumed += clock.stop();
    }
    std::cerr << "best value " << best_value << "\n";

    int value;
    for (size_t i=(all_move ? 0 : move_id); i<=move_id; ++i) {
      std::cerr << "root " << moves[i] << "\n";
      DoUndoMoveLock l(state, moves[i]);
      pv.clear();
      pv.push_back(moves[i]);
      misc::PerfMon clock;
      quiesce.quiesce(state, value, pv, best_value-300, best_value+300);
      consumed += clock.stop();
      std::cerr << pv << value << "\n";
    }
  }
  std::cerr << "cycles/node " << (double)consumed/quiesce.nodeCount() << "\n";
  std::cerr << "node count " << quiesce.nodeCount() << "\n";  
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
