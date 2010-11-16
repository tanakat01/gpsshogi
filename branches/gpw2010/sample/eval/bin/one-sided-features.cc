#include "pvFile.h"
#include "pvVector.h"
#include "eval/eval.h"
#include "eval/evalFactory.h"
#include "osl/apply_move/applyMove.h"
#include "osl/state/numEffectState.h"
#include "osl/record/kisen.h"
#include "osl/eval/ml/openMidEndingEval.h"
#include "osl/progress/ml/newProgress.h"

#include <boost/program_options.hpp>
#include <boost/scoped_ptr.hpp>
#include <valarray>
#include <iostream>

namespace po = boost::program_options;
using namespace osl;

int main(int argc, char **argv)
{
  std::string kisen_filename;
  std::string eval_type, eval_file;
  std::vector<std::string> pv_filenames;
  double positive_ratio, negative_ratio;

  boost::program_options::options_description command_line_options;
  command_line_options.add_options()
    ("pv-file", po::value<std::vector<std::string> >(),
     "filename containing PVs")
    ("kisen-file,k",
     po::value<std::string>(&kisen_filename)->default_value(""),
     "Kisen filename corresponding to pv file")
    ("eval-file,f",
     po::value<std::string>(&eval_file)->default_value(""),
     "Eval data filename")
    ("eval,e",
     po::value<std::string>(&eval_type)->default_value(std::string("piece")),
     "evaluation function (piece, rich0, rich1)")
    ("positive-ratio",
     po::value<double>(&positive_ratio)->default_value(0.9),
     "Show features with more than this positive example ratio")
    ("negative-ratio",
     po::value<double>(&negative_ratio)->default_value(0.9),
     "Show features with less than this negative example ratio")
    ;
  po::variables_map vm;
  try
  {
    po::store(po::parse_command_line(argc, argv, command_line_options), vm);
    po::notify(vm);
    if (vm.count("pv-file"))
      pv_filenames = vm["pv-file"].as<std::vector<std::string> >();
    else
    {
      std::cerr << "PV file wasn't specified" << std::endl;
      return 1;
    }
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << command_line_options << std::endl;
    return 1;
  }

  if (!osl::eval::ml::OpenMidEndingEval::setUp()) {
    std::cerr << "OpenMidEndingEval set up failed";
    return 1;
  }
  if (!osl::progress::ml::NewProgress::setUp()) {
    std::cerr << "NewProgress set up failed";
    return 1;
  }

  boost::scoped_ptr<gpsshogi::Eval> my_eval;
  my_eval.reset(gpsshogi::EvalFactory::newEval(eval_type));
  if (my_eval == NULL)
  {
    std::cerr << "unknown eval type " << eval_type << std::endl;
    return 1;
  }
  if (!my_eval->load(eval_file.c_str()))
  {
    std::cerr << "failed to load eval data: "
	      << eval_type << " " << eval_file << std::endl;
    return 1;
  }

  osl::record::KisenFile kisen(kisen_filename);
  std::vector<osl::Move> moves;
  osl::state::NumEffectState state(kisen.getInitialState());
  std::valarray<int> positive_position_count(my_eval->dimension());
  std::valarray<int> negative_position_count(my_eval->dimension());
  positive_position_count = 0;
  negative_position_count = 0;

  for (size_t i = 0; i < pv_filenames.size(); ++i)
  {
    gpsshogi::PVFileReader pr(pv_filenames[i].c_str());
    int record, position;
    int cur_record = -1;
    int cur_position = 0;
    while (pr.newPosition(record, position))
    {
      if (record != cur_record)
      {
	cur_record = record;
	moves = kisen.getMoves(cur_record);
      }
      if (position == 0)
      {
	state = osl::state::NumEffectState(kisen.getInitialState());
	cur_position = 0;
      }
      else
      {
	while (position > cur_position)
	{
	  osl::apply_move::ApplyMoveOfTurn::doMove(state, moves[cur_position]);
	  ++cur_position;
	} 
      }
      gpsshogi::PVVector pv;
      bool first = true;
      vector<std::pair<int, double> > diffs;
      diffs.reserve(my_eval->maxActive() * 2);
      while (pr.readPv(pv))
      {
	osl::NumEffectState current_state(state);
	for (size_t j = 0; j < pv.size(); ++j)
	{
	  osl::apply_move::ApplyMoveOfTurn::doMove(current_state, pv[j]);
	}
	double value;
	my_eval->features(state, value, diffs);

	if (first)
	{
	  for (size_t j = 0; j < diffs.size(); ++j)
	  {
	    ++positive_position_count[diffs[j].first];
	  }
	  first = false;
	}
	else
	{
	  for (size_t j = 0; j < diffs.size(); ++j)
	  {
	    ++negative_position_count[diffs[j].first];
	  }
	}
	pv.clear();
	diffs.clear();
      }
    }
  }

  std::valarray<double> scaled_weights(my_eval->dimension());
  my_eval->saveWeight(&scaled_weights[0]);
  for (size_t i = 0; i < my_eval->dimension(); ++i)
  {
    const int sum = positive_position_count[i] + negative_position_count[i];
    if (sum > 10)
    {
      const double ratio =
	static_cast<double>(positive_position_count[i]) / sum;
      if (ratio < negative_ratio || ratio > positive_ratio)
      {
	std::cout << "index " << i << " "
		  << my_eval->findFeature(i).get<0>()
		  << " " << ratio
		  << " " << sum
		  << " " << positive_position_count[i]
		  << " " << negative_position_count[i]
		  << " " << scaled_weights[i]
		  << std::endl;
      }
    }
  }
  return 0;
}
