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
#include "osl/oslConfig.h"

#include <boost/scoped_ptr.hpp>
#include <boost/lexical_cast.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <libgen.h>

using namespace osl;
using namespace osl::game_playing;

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-a num-analyze-moves=3] [-C] [-c] [-e progress=default,piece] [-f #moves] [-l search-limit=2000] [-L hash-limit=-6] [-t table-size=500 (*10000) -t check-table-size=500 (*10000)] "
       << "[-o log-file=mtdfstat.log] [-d log-margin=0] "
       << "[-O result-output-file] "
       << "[-i iterative-deeepening-initial-limit=400] [-s iterative-deeepening-step=200] "
       << "[-p pair_table_filename=../data/sibling.pair] "
       << "[-n maximum-number-of-search-nodes] [-D dot-limit] "
       << "[-S seconds=120] "
       << "csa-filenames" << endl
       << "-C use captureCheckMoveGen\n"
       << "-c play continuously by self-play\n"
#ifdef OSL_SMP
       << "-N number-of-processors=4\n"
#endif
       << endl;
  cerr << "e.g. ./mtdfstat -P -C -i 400 -s 200  -d 600 -a 3 -l 1600 -t 600 -L 0 -n 200000 ../data/www/tanase/2.csa\n";
  exit(1);
}

void processFile(SearchPlayer& player, const char *filename);
SearchPlayer *make_player(bool use_rp, const char *eval_type);

const char *log_filename="mtdfstat.log";
const char *dot_filename="mtdfstat.dot";
int dot_limit=0;
size_t go_forward=0;
int num_correct=0, num_total=0;
int num_print_bestmoves = 3;
int seconds = 120;
bool self_play=false;
int verbose = 2;

boost::scoped_ptr<misc::log::PerformanceLog> logger;

unsigned int to_uint(const char *string)
{
  return boost::lexical_cast<unsigned int>(string);
}
unsigned int to_int(const char *string)
{
  return boost::lexical_cast<int>(string);
}

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool use_rp = false;
  const char *eval_type = "progress";
  const std::string pair_table =
    osl::OslConfig::home() + "/data/sibling-attack.pair";
  const char *pair_table_filename=pair_table.c_str();
  std::string htmlFileName = "mtdfstat";
  int search_limit=2000;
  int table_size=5000000;
  int check_table_size=5000000;
  int log_margin=0;
  int record_limit=-5;
  int initial_limit = 400, deepening_step=200;
  int node_limit = 1600000;
#ifdef OSL_SMP
  int num_proc=4;
#endif

  extern char *optarg;
  extern int optind;
    
  char c;
  while ((c = getopt(argc, argv, "a:cCD:e:f:d:i:n:s:S:l:L:t:T:p:o:O:vhV:N:")) != EOF)
  {
    switch(c)
    {
    case 'a':	num_print_bestmoves = to_int(optarg);
      break;
    case 'c':	self_play = true;
      break;
    case 'C':	use_rp = true;
      break;
    case 'd':	log_margin = to_int(optarg);
      break;
    case 'D':	dot_limit = to_int(optarg);
      break;
    case 'e':	eval_type = optarg;
      break;
    case 'f':	go_forward = to_uint(optarg);
      break;
    case 'i':	initial_limit = to_int(optarg);
      break;
    case 's':	deepening_step = to_int(optarg);
      break;
    case 'l':	search_limit = to_int(optarg);
      break;
    case 'L':	record_limit = to_int(optarg);
      break;
    case 'n':	node_limit = to_int(optarg);
      break;
    case 't':	table_size = to_int(optarg)*10000;
      break;
    case 'T':	check_table_size = to_int(optarg)*10000;
      break;
    case 'p':	pair_table_filename = optarg;
      break;
    case 'o':	log_filename = optarg;
      break;
    case 'O':   htmlFileName = optarg;
      break;
    case 'S':	seconds = to_int(optarg);
      break;
    case 'V':   verbose = to_int(optarg);
      break;
#ifdef OSL_SMP
    case 'N':   num_proc = to_int(optarg);
      break;
#endif
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (argc < 1))
    usage(program_name);

  bool load_success = true;
  if (eval_type == std::string("progress"))
  {
    load_success = eval::ProgressEval::setUp(pair_table_filename);
  }
  if (! load_success)
  {
    std::cerr << pair_table_filename << " read error\n";
    return 1;
  }

  boost::scoped_ptr<SearchPlayer> player;

  if (htmlFileName == "-")
  {
    logger.reset(new misc::log::TextPerformanceLog());
  }
  else
  {
    if (htmlFileName == "mtdfstat")
    {
      std::ostringstream ss;
      ss << htmlFileName << search_limit << ".html";
      htmlFileName = ss.str();
    }
    logger.reset(new misc::log::HtmlPerformanceLog(htmlFileName.c_str(), "mtdfstat"));
  }

#ifdef OSL_SMP
  osl::search::parallelSearch.setNumCPUs(num_proc);
#endif
  for (int i=0; i<argc; ++i)
  {
    SearchRecorder *recorder = new SearchRecorder(log_filename);
    recorder->setLogMargin(log_margin);
    recorder->stream() << "test started"
		       << " with limit " << search_limit 
		       << " table_size " << table_size << "\n";
    player.reset(make_player(use_rp, eval_type));
    player->resetRecorder(recorder);
    player->setVerbose();
    player->setDepthLimit(search_limit, initial_limit, deepening_step);
    player->setNodeLimit(node_limit);
    player->setTotalCheckmateLimit(check_table_size);
    player->setTableLimit(table_size, record_limit);
    player->setNextIterationCoefficient(1.0);

    processFile(*player, argv[i]);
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

    const unsigned int nodes 
      = recorder.nodeCount() + recorder.quiescenceCount();
    misc::PerfMon::message(cycles, "search ", nodes);
    misc::PerfMon::message(cycles, "search+checkmate ", 
			   nodes + recorder.checkmateCount());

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

    if (num_print_bestmoves && verbose >= 2)
    {
      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineTopLevel(state.state().getHash(), num_print_bestmoves);
    }
    if (dot_limit) 
    {
      std::ofstream os(dot_filename);
      search::analyzer::DotAnalyzerProof analyzer(table, os);
      if ((! self_play) && (go_forward < moves.size()))
      {
	analyzer.analyzeSequence(key, dot_limit,
			 &moves[go_forward], &moves[moves.size()]);
      }
      else
      {
	analyzer.analyze(key, dot_limit);
      }
    }
    
    if (num_print_bestmoves && verbose >= 2)
    {
      if (!best_move.isNormal())	
	break;
      state.pushMove(best_move);
      printer.print(state.state());

      TableAnalyzer analyzer(table, std::cout);
      analyzer.examineUpperBounds(state.state().getHash(), num_print_bestmoves);
    }

    if ((! self_play) && (go_forward < moves.size()))
    {
      if (verbose >= 2)
      {
	std::cout << " correct move: " << moves[go_forward] << "\n";
	std::cout << "search result: " << best_move << "\n";
      }
      logger->record(basename(const_cast<char*>(filename)), 
		     moves[go_forward], best_move, nodes, cycles,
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

SearchPlayer *make_player(bool use_rp, const char *eval_type)
{
#ifdef USE_FULL_WIDTH
  if (use_rp)
  {
#endif
    if (eval_type == std::string("progress"))
    {
#ifndef NDEBUG
      // return new ProgressMtdfDebug();
      return new ProgressMtdfPlayer();
#else
      return new ProgressMtdfPlayer();
#endif
    }
    else if (eval_type == std::string("piece"))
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
