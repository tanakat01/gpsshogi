#include "analyzer.h"
#include "eval.h"
#include "osl/move_generator/allMoves.h"
#include "osl/record/kisen.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"

#include <boost/ptr_container/ptr_vector.hpp>
#include <boost/scoped_ptr.hpp>
#include <boost/program_options.hpp>
#include <boost/thread/thread.hpp>
#include <string>
#include <iostream>
#include <ctime>

// TODO:
// - simple quiesce + PV
// - table piece eval
// 

namespace po = boost::program_options;
using namespace osl;

void analyze(size_t split, const std::string& output_prefix, 
	     size_t loop_count, const std::string& kisen_file_name);
void analyze_x(size_t split, const std::string& output_prefix, 
	       size_t loop_count, const std::string& kisen_file_name);

std::string eval_type;
int main(int argc, char **argv)
{
  size_t num_records;
  size_t num_cpus;
  std::string output_prefix;
  std::string kisen_file_name;
  po::options_description options("all_options");

  options.add_options()
    ("num-records,n",
     po::value<size_t>(&num_records)->default_value(0),
     "number of records to be analyzed (all if 0)")
    ("num-cpus,N",
     po::value<size_t>(&num_cpus)->default_value(1),
     "number cpus to be used")
    ("output,o",
     po::value<std::string>(&output_prefix)->default_value("./"),
     "directory to write files (e.g., tmp/)")
    ("kisen-file,k",
     po::value<std::string>(&kisen_file_name)->default_value("../../../data/kisen/01.kif"),
     "filename for records to be analyzed")
    ("eval,e",
     po::value<std::string>(&eval_type)->default_value(std::string("piece")),
     "evaluation function (king or piece)")
    ("write-matrix,X", "write down x matrix instead of learning")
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
  if (num_cpus == 0 || num_cpus > 8) {
    std::cerr << "do you really have so many cpus? " << num_cpus << "\n";
    return 1;
  }    

  if (vm.count("write-matrix"))
    analyze_x(num_cpus, output_prefix, num_records, kisen_file_name);
  else
    analyze(num_cpus, output_prefix, num_records, kisen_file_name);
}

struct AnalyzeInThread
{
  gpsshogi::Analyzer& analyzer;
  const std::string& kisen_file_name;
  size_t first, last;
  AnalyzeInThread(gpsshogi::Analyzer& a,
		  const std::string& k, 
		  size_t f, size_t l) 
    : analyzer(a), kisen_file_name(k), first(f), last(l)
  {
  }
  void operator()()
  {
    KisenFile kisen_file(kisen_file_name.c_str());

    std::cerr << "thread " << first << " " << last << "\n";
    for (size_t i=first; i<last; i++)
    {
      if (i % 10 == 0) {
	if (i % 100 == 0)
	  std::cerr << "\n* " << i << "\n";
	else
	  std::cerr << ".";
      }

      NumEffectState state(kisen_file.getInitialState());
      const vector<Move> moves=kisen_file.getMoves(i);

      analyzer.analyzeRecord(state, moves);
    }
    std::cerr << "\n";
  }
};


void analyze(size_t split, const std::string& output_prefix, 
	     size_t num_records, const std::string& kisen_file_name)
{
  boost::scoped_ptr<gpsshogi::Eval> eval;
  if (eval_type == "piece") {
    eval.reset(new gpsshogi::PieceEval());
  }
  else if (eval_type == "king") {
    eval.reset(new gpsshogi::KingEval());
  }
  else {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }
  std::string log_filename = output_prefix + "log.txt";
  std::ofstream olog(log_filename.c_str());

  KisenFile kisen_file(kisen_file_name.c_str());
  if (num_records==0)
    num_records=kisen_file.size();

  boost::ptr_vector<gpsshogi::Analyzer> analyzers(split);
  boost::ptr_vector<gpsshogi::RealAnalyzer> helpers;
  for (size_t i=0; i<split; ++i) {
    helpers.push_back(new gpsshogi::RealAnalyzer(eval.get()));
    analyzers.push_back(new gpsshogi::Analyzer(eval.get(), &helpers[i]));
  }
    
  for (size_t l=0; l<100; ++l) {
    const time_t now = time(0);
    std::cerr << ctime(&now);
    boost::ptr_vector<boost::thread> threads(split);
    size_t next = 0;
    for (size_t i=0; i<split; ++i) {
      const size_t new_next 
	= (i+1 == split) ? num_records : next+num_records/split;

      threads.push_back
	(new boost::thread(AnalyzeInThread
			   (analyzers[i], kisen_file_name, next, new_next)));
      next = new_next;
    }

    threads[0].join();
    for (size_t i=1; i<split; ++i) {
      threads[i].join();
      analyzers[0].merge(analyzers[i]);
      analyzers[i].reset();
    }

    const double error = helpers[0].averageErrors();
    std::cerr << "loop " << l << " e " << error
	      << " (" << helpers[0].numInstances() << ") " << std::endl;
    olog << "loop " << l << " e " << error
	 << " (" << helpers[0].numInstances() << ") " << std::endl;
    
    int delta = 5;
    if (l > 40)
      delta = 1;
    else if (l > 15)
      delta = 2;
    analyzers[0].update(delta);

    eval->showSummary(std::cerr);
    std::ostringstream ss;
    ss << output_prefix << l << ".txt";
    eval->save(ss.str().c_str());
    if (error < 0.01)
      break;
  }
}

void analyze_x(size_t split, const std::string& output_prefix, 
	       size_t num_records, const std::string& kisen_file_name)
{
  boost::scoped_ptr<gpsshogi::Eval> eval;
  if (eval_type == "piece") {
    eval.reset(new gpsshogi::PieceEval());
  }
  else if (eval_type == "king") {
    eval.reset(new gpsshogi::KingEval());
  }
  else {
    std::cerr << "unknown eval type " << eval_type << "\n";
    throw std::runtime_error("unknown eval type");
  }
  std::string x_filename = output_prefix + "x.txt";
  std::string y_filename = output_prefix + "y.txt";

  KisenFile kisen_file(kisen_file_name.c_str());
  if (num_records==0)
    num_records=kisen_file.size();

  gpsshogi::LogAnalyzer helper(eval.get(), x_filename.c_str(),
			       y_filename.c_str());
  gpsshogi::Analyzer analyzer(eval.get(), &helper);
    
  const time_t now = time(0);
  std::cerr << ctime(&now);
  boost::ptr_vector<boost::thread> threads(split);
  size_t next = 0;
  for (size_t i=0; i<split; ++i) {
    const size_t new_next 
      = (i+1 == split) ? num_records : next+num_records/split;

    threads.push_back
      (new boost::thread(AnalyzeInThread
			 (analyzer, kisen_file_name, next, new_next)));
    next = new_next;
  }

  for (size_t i=0; i<split; ++i) {
    threads[i].join();
  }
  std::cerr << "\n";
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
