#include "options.h"

#include "osl/game_playing/gameState.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/searchPlayer.tcc"

#include "osl/search/mtdf.h"
#include "osl/search/mtdf.tcc"
#include "osl/search/nullWindowSearch.tcc"
#include "osl/search/quiescenceWindow.tcc"
#include "osl/search/searchRecorder.h"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/search/analyzer/tableAnalyzer.h"
#include "osl/search/analyzer/dotAnalyzerProof.h"
#ifdef OSL_SMP
#  include "osl/search/parallelSearch.h"
#endif
#include "osl/category/standardMoveGenerator.h"
#include "osl/category/fWMoveGen.h"

#include "osl/record/csaRecord.h"
#include "osl/misc/perfmon.h"
#include "osl/record/kanjiPrint.h"
#include "osl/state/hashEffectState.h"
#include "osl/eval/pieceEval.h"
#include "osl/eval/progressEval.h"
#include "osl/moveLogProb.h"
#include "osl/sennichite.h"
#include "osl/misc/log/htmlPerformanceLog.h"
#include "osl/misc/log/textPerformanceLog.h"

#include <boost/scoped_ptr.hpp>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <libgen.h>

using namespace osl;
using namespace osl::game_playing;

void processFile(SearchPlayer& player, const char *filename);
SearchPlayer *make_player(bool use_rp, const std::string& eval_type);

SearchOptions search_options;
EvalOptions eval_options;
AnalyzeOptions analyze_options("mtdfstat");

size_t go_forward;
int num_correct=0, num_total=0;
int seconds;
bool self_play=false;
int verbose = 2;

boost::scoped_ptr<misc::log::PerformanceLog> logger;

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
     po::value<std::string>(&html_filename)->default_value(std::string("mtdfstat")),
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

  if (eval_options.eval_type == "progress")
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

  boost::scoped_ptr<SearchPlayer> player;

  if (html_filename == "-")
  {
    logger.reset(new misc::log::TextPerformanceLog());
  }
  else
  {
    if (html_filename == "mtdfstat")
    {
      std::ostringstream ss;
      ss << html_filename << search_options.search_limit << ".html";
      html_filename = ss.str();
    }
    logger.reset(new misc::log::HtmlPerformanceLog(html_filename.c_str(), "mtdfstat"));
  }

#ifdef OSL_SMP
  osl::search::parallelSearch.setNumCPUs(search_options.num_cpus);
#endif
  for (size_t i=0; i<filenames.size(); ++i)
  {
    SearchRecorder *recorder
      = new SearchRecorder(analyze_options.log_filename.c_str());
    recorder->setLogMargin(analyze_options.log_margin);
    recorder->stream() << "test started"
		       << " with limit " << search_options.search_limit 
		       << " table_size " << search_options.table_size << "\n";
    player.reset(make_player(use_rp, eval_options.eval_type));
    player->resetRecorder(recorder);
    player->setVerbose(verbose);
    search_options.setConfig(*player);
    player->setNextIterationCoefficient(1.0);

    processFile(*player, filenames[i].c_str());
    if (verbose >= 2)
      std::cout << "performance " << num_correct << " / " << num_total << "\n";
  }
}

void processFile(SearchPlayer& player, const char *filename)
{
  record::KanjiPrint printer(std::cout);

  if (verbose >= 2)
    std::cout << "\n\nloading " << filename;
  CsaFile file(filename);
  const vector<osl::Move> moves = file.getRecord().getMoves();
  GameState state(file.getInitialState());
  
  go_forward = std::min(go_forward, moves.size());
  for (unsigned int i=0; i<go_forward; ++i)
    state.pushMove(moves[i]);
  if (verbose >= 2)
    std::cout << " done\n";

  const SearchRecorder& recorder = player.recorder();
  recorder.stream() << "\nTesting" << filename
		    << state.state() << "\n";
  do
  {
    misc::PerfMon clock;
    const Move best_move
      = player.searchWithSecondsForThisMove(state, seconds).move; // ¤È¤¯
    const unsigned long long cycles = clock.stop();
    int depth = 0;

    const unsigned int nodes = recorder.nodeCount();
    const unsigned int qnodes = recorder.quiescenceCount();
    if (verbose) {
      misc::PerfMon::message(cycles, "search ", nodes + qnodes);
      misc::PerfMon::message(cycles, "search+checkmate ", 
			     nodes + qnodes + recorder.checkmateCount());
    }
    if (verbose >= 2)
      std::cout << best_move << "\n";
    
    const SimpleHashTable& table = *player.table();
    const HashKey& key = state.state().getHash();
    const SimpleHashRecord *record = table.find(key);
    if (record)
    {
      if (record->hasUpperBound(100) && verbose >= 2)
	std::cout << "<= " << record->upperBound() << "\n";
      if (record->hasLowerBound(100) && verbose >= 2)
	std::cout << ">= " << record->lowerBound() << "\n";
      if (record->lowerLimit() > record->upperLimit())
	depth = record->lowerLimit();
      else
	depth = record->upperLimit();
    }
    else
    {
      if (verbose >= 2)
	std::cout << "value is not available\n";
    }

    if (analyze_options.num_print_bestmoves && verbose >= 2)
    {
      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineTopLevel(state.state().getHash(), 
			       analyze_options.num_print_bestmoves);
    }
    if (analyze_options.dot_limit) 
    {
      std::ofstream os(analyze_options.dot_filename.c_str());
      search::analyzer::DotAnalyzerProof analyzer(table, os);
      if ((! self_play) && (go_forward < moves.size()))
      {
	analyzer.analyzeSequence(key, analyze_options.dot_limit,
				 &moves[go_forward], &moves[moves.size()]);
      }
      else
      {
	analyzer.analyze(key, analyze_options.dot_limit);
      }
    }
    
    if (analyze_options.num_print_bestmoves && verbose >= 2)
    {
      if (!best_move.isNormal())	
	break;
      state.pushMove(best_move);
      printer.print(state.state());

      TableAnalyzer analyzer(table, std::cout);
      analyzer.examineUpperBounds(state.state().getHash(), 
				  analyze_options.num_print_bestmoves);
    }

    if ((! self_play) && (go_forward < moves.size()))
    {
      if (verbose >= 2)
      {
	std::cout << " correct move: " << moves[go_forward] << "\n";
	std::cout << "search result: " << best_move << "\n";
      }
      logger->record(basename(const_cast<char*>(filename)), 
		     moves[go_forward], best_move, nodes, qnodes, cycles,
		     depth);
      if (best_move == moves[go_forward])
	++num_correct;
      ++num_total;
    }
  } while (self_play);
}

/* ------------------------------------------------------------------------- */

#ifdef USE_FULL_WIDTH
#  ifndef NDEBUG
/**
 * Á´ÉýÃµº÷ + ¶ð³ä (debug)
 */
class FullWidthPlainMtdf : public SearchPlayer
{
public:
  const MoveWithComment
  searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<PieceEval,FWMoveGen,SimpleHashTable,SearchRecorder,
      FullWidthMoveProbability> mtdf_t;
    setUpTable(gs, mtdf_t::winValue(BLACK), 0, mtdf_t::winValue(WHITE));
    searcher.reset(new mtdf_t(gs.state(), *table_ptr, *recorder_ptr));
    return search<mtdf_t>(gs, seconds);
  }
  ComputerPlayer* clone() const 
  {
    return cloneIt(*this); 
  }
};
#  else
/**
 * Á´ÉýÃµº÷ + ¶ð³ä
 */
class FullWidthPlainMtdf : public SearchPlayer
{
public:
  const MoveWithComment
  searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<PieceEval,FWMoveGen,SimpleHashTable,CountRecorder,
      FullWidthMoveProbability> mtdf_t;
    setUpTable(gs, mtdf_t::winValue(BLACK), 0, mtdf_t::winValue(WHITE));
    searcher.reset(new mtdf_t(gs.state(), *table_ptr, *recorder_ptr));
    return search<mtdf_t>(gs, seconds);
  }
  ComputerPlayer* clone() const 
  {
    return cloneIt(*this); 
  }
};
#  endif
#endif

#ifndef NDEBUG
/**
 * ¼Â¸½³ÎÎ¨Ãµº÷ + ¶ð³ä (debug)
 */
class PlainMtdfDebug : public SearchPlayer
{
public:
  const MoveWithComment
  searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<PieceEval,StandardMoveGenerator,
      SimpleHashTable,SearchRecorder,RealizationProbability> mtdf_t;
    setUpTable(gs, 0);

    searcher.reset(new mtdf_t(gs.state(), *checkmate_ptr, *table_ptr, *recorder_ptr));
    return SearchPlayer::search<mtdf_t>(gs, seconds);
  }
  ComputerPlayer* clone() const 
  {
    return cloneIt(*this); 
  }
};
#endif

SearchPlayer *make_player(bool use_rp, const std::string& eval_type)
{
#ifdef USE_FULL_WIDTH
  if (use_rp)
  {
#endif
    if (eval_type == "progress")
    {
#ifndef NDEBUG
      // return new ProgressMtdfDebug();
      return new ProgressMtdfPlayer();
#else
      return new ProgressMtdfPlayer();
#endif
    }
    else if (eval_type == "piece")
    {
#ifndef NDEBUG
      return new PlainMtdfDebug();
#else
      return new PlainMtdfPlayer();
#endif
    }
#ifdef USE_FULL_WIDTH
  }
  else			// Á´ÉýÃµº÷
  {
    if (eval_type == std::string("piece"))
    {
      return new FullWidthPlainMtdf();
    }
  }
#endif
  throw std::runtime_error("unsupported eval_type");
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
