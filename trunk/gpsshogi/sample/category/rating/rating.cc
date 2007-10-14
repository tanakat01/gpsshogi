/* rating.cc
 */
// http://remi.coulom.free.fr/Amsterdam2007/

#include "osl/rating/bradleyTerry.h"
#include "osl/rating/ratingEnv.h"
#include "osl/checkmate/immediateCheckmate.h"
#include "osl/state/numEffectState.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/effect_util/sendOffPosition.h"
#include "osl/effect_util/pin.h"
#include "osl/apply_move/applyMove.h"
#include "osl/record/kisen.h"
#include "osl/record/csaRecord.h"
#include "osl/stat/average.h"
#include "osl/stat/histogram.h"

#include <boost/program_options.hpp>
#include <boost/scoped_ptr.hpp>
#include <algorithm>
#include <string>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <unistd.h>

// more bigram attack

using namespace osl;
using namespace osl::rating;

namespace po = boost::program_options;

void analyze();

size_t kisen_start, num_records;
std::string kisen_filename;
int verbose;
std::string output_directory, input_directory;
bool verify_mode;
std::string csa_filename;
size_t num_cpus;
std::string feature_type;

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
     po::value<bool>(&verify_mode)->default_value(false),
     "verify instead of learn")
    ("csa-filename",
     po::value<std::string>(&csa_filename)->default_value(""),
     "position of csa filename for verify")
    ("feature-type",
     po::value<std::string>(&feature_type)->default_value("standard"),
     "standard, capture or tactical")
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

/* ------------------------------------------------------------------------- */

void verify(const FeatureSet& f,
	    NumEffectState& state, const vector<Move>& moves,
	    stat::Average& order, stat::Histogram& order_hist)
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
      f.generateRating(state, env, my_moves);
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
    env.my_pin = effect_util::Pin::make(state, state.getTurn());
    env.op_pin = effect_util::Pin::make(state, alt(state.getTurn()));
  }
}

void verify(const FeatureSet& f)
{
  std::cerr << std::setprecision(3);
  stat::Average order;
  stat::Histogram order_hist(10,10);
  if (! csa_filename.empty()) {
    record::csa::CsaFile csa(csa_filename);
    NumEffectState state(csa.getInitialState());
    const vector<Move> moves = csa.getRecord().getMoves();
    verify(f, state, moves, order, order_hist);
  }
  else {
    KisenFile kisen_file(kisen_filename.c_str());
    if (num_records==0)
      num_records=kisen_file.size();
    for (size_t i=0; i<num_records; i++) {
      NumEffectState state(kisen_file.getInitialState());
      const vector<Move> moves=kisen_file.getMoves(i+kisen_start);
      verify(f, state, moves, order, order_hist);
    }
  }
  std::cerr << order.getAverage() << "\n";
  order_hist.show(std::cerr);
}

void analyze()
{
  boost::scoped_ptr<FeatureSet> f;
  if (feature_type == "standard") 
    f.reset(new StandardFeatureSet(true));
  else if (feature_type == "capture")
    f.reset(new CaptureSet(true));
  else if (feature_type == "tactical")
    f.reset(new TacticalSet(true));
  else {
    std::cerr << "unknown feature set " << feature_type << "\n";
    return;
  }
  f->tryLoad(input_directory);

  if (verbose > 1)
    for (size_t i=0; i<f->groupSize(); ++i)
      f->showGroup(std::cerr, i);
  
  if (verify_mode)
    verify(*f);
  else {
    BradleyTerry b(*f, kisen_filename, kisen_start);
    b.setNumCpus(num_cpus);
    b.setVerbose(verbose);
    b.setNumRecords(num_records);

    b.setOutputDirectory(output_directory);
    b.iterate();
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
