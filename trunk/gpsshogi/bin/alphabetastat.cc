#include "options.h"

#include "osl/search/alphaBeta.h"
#include "osl/search/alphaBeta2.h"
#if 0
#  include "osl/search/alphaBeta.tcc"
#  include "osl/search/plainNullWindowSearch.tcc"
#  include "osl/search/quiescenceSearch.tcc"
#  include "osl/search/quiescenceWindow.tcc"
#endif
#include "osl/search/searchRecorder.h"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/search/analyzer/tableAnalyzer.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/category/fWMoveGen.h"
#include "osl/misc/perfmon.h"
#include "osl/record/kanjiPrint.h"
#include "osl/record/csaRecord.h"
#include "osl/state/hashEffectState.h"
#include "osl/eval/ppair/piecePairRawEval.h"
#include "osl/eval/pieceEval.h"
#include "osl/eval/progressEval.h"
#include "osl/moveLogProb.h"
#include "osl/apply_move/applyMove.h"
#include "osl/misc/log/htmlPerformanceLog.h"

#include <boost/scoped_ptr.hpp>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>
#include <libgen.h>

using namespace osl;

template <class AlphaBetaType>
void processFile(const char *filename);

SearchOptions search_options;
EvalOptions eval_options;
AnalyzeOptions analyze_options("alphabeta");

size_t go_forward=0;
int num_correct=0, num_total=0;
int seconds;
bool self_play=false;
int verbose = 2;

#ifdef USE_FULL_WIDTH
// Á´ÉýÃµº÷
#  ifndef NDEBUG
typedef AlphaBeta<PieceEval,FWMoveGen,SimpleHashTable,SearchRecorder,
		  FullWidthMoveProbability> AlphaBeta;
#  else
typedef AlphaBeta<PieceEval,FWMoveGen,SimpleHashTable,CountRecorder,
		  FullWidthMoveProbability> AlphaBeta;
#  endif
// Á´ÉýÃµº÷ + ProgressEval
#  ifndef NDEBUG
typedef AlphaBeta<eval::ProgressEval,FWMoveGen,SimpleHashTable,SearchRecorder,
		  FullWidthMoveProbability> AlphaBetaProgress;
#  else
typedef AlphaBeta<eval::ProgressEval,FWMoveGen,SimpleHashTable,CountRecorder,
		  FullWidthMoveProbability> AlphaBetaProgress;
#  endif
#endif
// ¥«¥Æ¥´¥ê
#ifndef NDEBUG
typedef AlphaBeta<PieceEval,StandardMoveGenerator,SimpleHashTable,SearchRecorder,
		  RealizationProbability> AlphaBetaCaptureCheck;
#else
typedef AlphaBeta<PieceEval,StandardMoveGenerator,SimpleHashTable,CountRecorder,
		  RealizationProbability> AlphaBetaCaptureCheck;
#endif
// ¥«¥Æ¥´¥ê + ProgressEval
#ifndef NDEBUG
typedef AlphaBeta<eval::ProgressEval,StandardMoveGenerator,
		  SimpleHashTable,SearchRecorder,RealizationProbability> AlphaBetaProgressCaptureCheck;
#else
typedef AlphaBeta<eval::ProgressEval,StandardMoveGenerator,
		  SimpleHashTable,CountRecorder,RealizationProbability> AlphaBetaProgressCaptureCheck;
#endif

boost::scoped_ptr<misc::log::HtmlPerformanceLog> logger;
int main(int argc, char **argv)
{
  OslConfig::setVerbose(true);
  OslConfig::showOslHome();

  bool use_rp;
  std::string html_filename;

  po::options_description other_options("Other options");
  other_options.add_options()
    ("help", "produce help message")
    ("realization-probability,C", "use realization-probability (this is default unless USE_FULL_WIDTH is defined)")
    ("self-play,c", "play continuously by self-play")
    ("forward,f",
     po::value<size_t>(&go_forward)->default_value(0),
     "make moves from given position before search")
    ("html-filename,O",
     po::value<std::string>(&html_filename)->default_value(std::string("alphabetastat")),
     "html filename for search results")
    ("seconds,S",
     po::value<int>(&seconds)->default_value(120),
     "seconds for search")
    ("verbose,v", 
     po::value<int>(&verbose)->default_value(2),
     "set verboseness")
    ;
  po::options_description hidden("Hidden options");
  hidden.add_options()
    ("search-file", po::value<std::vector<std::string> >());

  po::options_description command_line_options;
  command_line_options.add(search_options.options).add(eval_options.options)
    .add(analyze_options.options).add(other_options).add(hidden);
  po::options_description visible_options("All options");
  visible_options.add(search_options.options).add(eval_options.options)
    .add(analyze_options.options).add(other_options);

  po::positional_options_description p;
  p.add("search-file", -1);

  po::variables_map vm;
  std::vector<std::string> filenames;
  try {
    po::store(po::command_line_parser(argc, argv).
	      options(command_line_options).positional(p).run(), vm);
    notify(vm);
    if (vm.count("help")) {
      std::cerr << "Usage: " << argv[0] << " [options] files" << std::endl;
      std::cout << visible_options << std::endl;
      return 0;
    }
    filenames = vm["search-file"].as<std::vector<std::string> >();
  }
  catch (std::exception& e) {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << "Usage: " << argv[0] << " [options] files" << std::endl;
    std::cerr << visible_options << std::endl;
    return 1;
  }

  self_play = vm.count("self-play");
#ifdef USE_FULL_WIDTH
  use_rp = true;
#else
  use_rp = vm.count("realization-probability");
#endif

  if (eval_options.eval_type == "progress"
      || eval_options.eval_type == "new")
  {
    const bool load_success 
      = eval_options.pair_table_filename.empty() 
      ? eval::ProgressEval::setUp()
      : eval::ProgressEval::setUp(eval_options.pair_table_filename.c_str());
    if (! load_success)
    {
      std::cerr << eval_options.pair_table_filename << " read error\n";
      return 1;
    }
  }
  
  {
    std::ostringstream ss;
    ss << html_filename << search_options.search_limit << ".html";
    html_filename = ss.str();
  }
  logger.reset(new misc::log::HtmlPerformanceLog(html_filename.c_str(), "alphabetastat"));

#ifdef OSL_SMP
  osl::search::parallelSearch.setNumCPUs(search_options.num_cpus);
#endif
  for (size_t i=0; i<filenames.size(); ++i)
  {
    const char *filename = filenames[i].c_str();
    processFile<AlphaBeta2>(filename);
#if 0
#ifdef USE_FULL_WIDTH
    if (use_rp)
    {
#endif
      if (eval_options.eval_type == "progress")
      {
	processFile<AlphaBetaProgressCaptureCheck>(filename);
      }
      else
      {
	processFile<AlphaBetaCaptureCheck>(filename);
      }
#ifdef USE_FULL_WIDTH
    }
    else			// Á´ÉýÃµº÷
    {
      if (eval_options.eval_type == "progress")
      {
	processFile<AlphaBetaProgress>(filename);
      }
      else
      {
	processFile<AlphaBeta>(filename);
      }
    }
#endif
#endif
    std::cout << "performance " << num_correct << " / " << num_total << "\n";
  }
}

template <class AlphaBetaType>
void processFile(const char *filename)
{
#if EXTRA_DEBUG
  static osl::SearchRecorder recorder(analyze_options.log_filename.c_str());
  recorder.setLogMargin(analyze_options.log_margin);
#else
  static osl::CountRecorder recorder;
#endif
  record::KanjiPrint printer(std::cout);
  
  std::cout << "\n\nloading " << filename << std::flush;

  CsaFile file(filename);
  SimpleState sstate = file.getInitialState();
  Record r = file.getRecord();
  const vector<osl::Move> moves=r.getMoves();

  MoveStack history;
  go_forward = std::min(go_forward, moves.size());
  for (unsigned int i=0; i<go_forward; ++i)
  {
    history.push(moves[i]);
    ApplyMoveOfTurn::doMove(sstate, moves[i]);
  }
  
  HashEffectState state(sstate);
  std::cout << " done\n" << std::flush;
#ifdef EXTRA_DEBUG
  recorder.stream() << "\nTesting" << filename
		    << " with limit " << search_options.search_limit 
		    << " table_size " << search_options.table_size << "\n"
		    << state << "\n";
#endif
  Move best_move;
  DualCheckmateSearcher<> checker;
  unsigned long long cycles;
  unsigned int nodes;
  int depth = 0;

  do
  {
    SimpleHashTable table(search_options.table_size,
			  search_options.table_record_limit);
    table.setVerbose(verbose);
    AlphaBetaType searcher(state,checker,&table,recorder);
    searcher.setNextIterationCoefficient(1.0);
    searcher.setHistory(history);
    misc::PerfMon clock;
    best_move = searcher.computeBestMoveIteratively
      (search_options.search_limit, 
       search_options.deepening_step, 
       search_options.initial_limit, 
       search_options.node_limit,
       misc::RealTime(seconds));
    cycles = clock.stop();
    nodes = recorder.nodeCount() + recorder.quiescenceCount();

    misc::PerfMon::message(cycles, "search ", nodes);
    misc::PerfMon::message(cycles, "search+checkmate ", 
			   nodes + recorder.checkmateCount());

    std::cout << best_move << "\n";
    const SimpleHashRecord *record = table.find(state.getHash());
    if (record)
    {
      if (record->hasUpperBound(100))
	std::cout << "<= " << record->upperBound() << "\n";
      if (record->hasLowerBound(100))
	std::cout << ">= " << record->lowerBound() << "\n";
      if (record->lowerLimit() > record->upperLimit())
	depth = record->lowerLimit();
      else
	depth = record->upperLimit();
    }
    else
      std::cout << "value is not available\n";

    {
      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineTopLevel(state.getHash(), 
			       analyze_options.num_print_bestmoves);
    }
    
    if (best_move.isNormal())
    {
      ApplyMoveOfTurn::doMove(state, best_move);
      history.push(best_move);
      // printer.print(state);
      std::cout << state;

      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineUpperBounds(state.getHash(), 
				  analyze_options.num_print_bestmoves);
    }
    else
      break;
  } while (self_play);
  
  if ((! self_play) && (go_forward < moves.size()))
  {
    std::cout << " correct move: " << moves[go_forward] << "\n";
    std::cout << "search result: " << best_move << "\n";
    logger->record(basename(const_cast<char*>(filename)), 
		   moves[go_forward], best_move, nodes, cycles, depth);
    if (best_move == moves[go_forward])
      ++num_correct;
    ++num_total;
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
