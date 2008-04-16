/* show-eval.cc
 */
#include "eval/eval.h"
#include "osl/record/csaRecord.h"
#include "osl/apply_move/applyMove.h"
#include <boost/scoped_ptr.hpp>
#include <boost/program_options.hpp>
#include <iostream>

namespace po = boost::program_options;
using namespace osl;
using namespace gpsshogi;

boost::scoped_ptr<gpsshogi::Eval> eval;
std::string eval_type, filename, csa_filename;

int main(int argc, char *argv[])
{
  po::options_description options("all_options");

  options.add_options()
    ("eval,e",
     po::value<std::string>(&eval_type)->default_value(std::string("piece")),
     "evaluation function (king or piece)")
    ("filename,f",
     po::value<std::string>(&filename)->default_value("irls.txt"),
     "filename for weights of evaluation function")
    ("csa-filename,c",
     po::value<std::string>(&csa_filename)->default_value(""),
     "filename of a position to evaluate")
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
    eval.reset(new gpsshogi::PieceEval());
  }
  else if (eval_type == "rich0") {
    eval.reset(new gpsshogi::RichEval(0));
  }
  else if (eval_type == "rich1") {
    eval.reset(new gpsshogi::RichEval(1));
  }
  else if (eval_type == "frich0") {
    eval.reset(new gpsshogi::RichEval(0, true));
  }
  else if (eval_type == "frich1") {
    eval.reset(new gpsshogi::RichEval(1, true));
  }
  else if (eval_type == "frich2") {
    eval.reset(new gpsshogi::RichEval(2, true));
  }
  else {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }
  if (! eval->load(filename.c_str())) {
    std::cerr << "load failed\n";
    return 1;
  }

  if (csa_filename != "") 
  {
    CsaFile file(csa_filename);
    NumEffectState state(file.getInitialState());
    Record r = file.getRecord();
    const osl::vector<osl::Move> moves=r.getMoves();
    for (size_t i=0; i<moves.size(); ++i) {
      std::cerr << state;
      std::cerr << "value " << eval->eval(state) << "\n";
      eval->showEvalSummary(state);
      ApplyMoveOfTurn::doMove(state, moves[i]);
    }
    std::cerr << state;
    std::cerr << "value " << eval->eval(state) << "\n";
    eval->showEvalSummary(state);
  }
  else 
  {
    eval->showAll(std::cout);
  }  
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
