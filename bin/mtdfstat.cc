#include "osl/game_playing/gameState.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/searchPlayer.tcc"

#include "osl/search/mtdf.h"
#include "osl/search/mtdf.tcc"
#include "osl/search/nullWindowSearch.tcc"
#include "osl/search/quiescenceSearch.tcc"
#include "osl/search/quiescenceWindow.tcc"
#include "osl/search/searchRecorder.h"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/search/analyzer/tableAnalyzer.h"
#include "osl/search/analyzer/dotAnalyzerProof.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/category/fWMoveGen.h"

#include "osl/record/csaRecord.h"
#include "osl/misc/perfmon.h"
#include "osl/record/kanjiPrint.h"
#include "osl/state/hashEffectState.h"
#include "osl/eval/ppair/piecePairRawEval.h"
#include "osl/eval/pieceEval.h"
#include "osl/eval/progressEval.h"
#include "osl/moveLogProb.h"
#include "osl/sennichite.h"
#include "htmlPerformanceLog.h"
#include "textPerformanceLog.h"

#include <boost/scoped_ptr.hpp>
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
  cerr << "Usage: " << prog << " [-a num-analyze-moves=3] [-C] [-c] [-e pair=default,piece,progress] [-f #moves] [-l search-limit=2000] [-L hash-limit=-6] [-t table-size=500 (*10000) -t check-table-size=500 (*10000)] "
       << "[-o log-file=mtdfstat.log] [-d log-margin=0] "
       << "[-O result-output-file] "
       << "[-i iterative-deeepening-initial-limit=400] [-s iterative-deeepening-step=200] "
       << "[-p pair_table_filename=../data/sibling.pair] "
       << "[-n maximum-number-of-search-nodes] [-D dot-limit] "
       << "[-S seconds=120] "
       << "csa-filenames" << endl
       << "-C use captureCheckMoveGen\n"
       << "-c play continuously by self-play\n"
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

boost::scoped_ptr<PerformanceLog> logger;
int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool use_rp = false;
  const char *eval_type = "progress";
  const char *pair_table_filename="../data/sibling-attack.pair";
  std::string htmlFileName = "mtdfstat";
  int search_limit=2000;
  int table_size=5000000;
  int check_table_size=5000000;
  int logMargin=0;
  int record_limit=-5;
  int initial_limit = 400, deepening_step=200;
  int node_limit = 1600000;

  extern char *optarg;
  extern int optind;
    
  char c;
  while ((c = getopt(argc, argv, "a:cCD:e:f:d:i:n:s:S:l:L:t:T:p:o:O:vh")) != EOF)
  {
    switch(c)
    {
    case 'a':	num_print_bestmoves = atoi(optarg);
      break;
    case 'c':	self_play = true;
      break;
    case 'C':	use_rp = true;
      break;
    case 'd':	logMargin = atoi(optarg);
      break;
    case 'D':	dot_limit = atoi(optarg);
      break;
    case 'e':	eval_type = optarg;
      break;
    case 'f':	go_forward = atoi(optarg);
      break;
    case 'i':	initial_limit = atoi(optarg);
      break;
    case 's':	deepening_step = atoi(optarg);
      break;
    case 'l':	search_limit = atoi(optarg);
      break;
    case 'L':	record_limit = atoi(optarg);
      break;
    case 'n':	node_limit = atoi(optarg);
      break;
    case 't':	table_size = atoi(optarg)*10000;
      break;
    case 'T':	check_table_size = atoi(optarg)*10000;
      break;
    case 'p':	pair_table_filename = optarg;
      break;
    case 'o':	log_filename = optarg;
      break;
    case 'O':   htmlFileName = optarg;
      break;
    case 'S':	seconds = atoi(optarg);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (argc < 1))
    usage(program_name);

  bool load_success = true;
  if (eval_type == std::string("pair"))
  {
    load_success = eval::PiecePairPieceEval::setUp(pair_table_filename);
  }
  else if (eval_type == std::string("progress"))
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
    logger.reset(new TextPerformanceLog());
  }
  else
  {
    if (htmlFileName == "mtdfstat")
    {
      std::ostringstream ss;
      ss << htmlFileName << search_limit << ".html";
      htmlFileName = ss.str();
    }
    logger.reset(new HtmlPerformanceLog(htmlFileName.c_str(), "mtdfstat"));
  }

  for (int i=0; i<argc; ++i)
  {
    SearchRecorder *recorder = new SearchRecorder(log_filename);
    recorder->setLogMargin(logMargin);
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

    processFile(*player, argv[i]);
    std::cout << "performance " << num_correct << " / " << num_total << "\n";
  }
}

void processFile(SearchPlayer& player, const char *filename)
{
  record::KanjiPrint printer(std::cout);

  std::cout << "\n\nloading " << filename;
  CsaFile file(filename);
  const vector<osl::Move> moves = file.getRecord().getMoves();
  GameState state(file.getInitialState());
  
  go_forward = std::min(go_forward, moves.size());
  for (unsigned int i=0; i<go_forward; ++i)
    state.pushMove(moves[i]);
  std::cout << " done\n";

  const SearchRecorder& recorder = player.recorder();
  recorder.stream() << "\nTesting" << filename
		    << state.state() << "\n";
  do
  {
    misc::PerfMon clock;
    const Move best_move = player.searchWithSecondsForThisMove(state, seconds); // ¤È¤¯
    const unsigned long long cycles = clock.stop();
    int depth = 0;

    const unsigned int nodes 
      = recorder.nodeCount() + recorder.quiescenceCount()
#if 0
      + recorder.checkmateCount()
#endif
      ;
    misc::PerfMon::message(cycles, "search finished", nodes);
    std::cout << best_move << "\n";
    
    const SimpleHashTable& table = *player.table();
    const HashKey& key = state.state().getHash();
    const SimpleHashRecord *record = table.find(key);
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

    if (num_print_bestmoves)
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
    
    if (num_print_bestmoves)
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
      std::cout << " correct move: " << moves[go_forward] << "\n";
      std::cout << "search result: " << best_move << "\n";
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
  const Move searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<PieceEval,FWMoveGen,SimpleHashTable,SearchRecorder,
      FullWidthMoveProbability> mtdf_t;
    setUpTable(gs, mtdf_t::winValue(BLACK), 0, mtdf_t::winValue(WHITE));
    mtdf_t searcher(gs.state(), *table_ptr, *recorder_ptr);
    return searchWithSecondsForThisMove(gs, searcher, seconds);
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
  const Move searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<PieceEval,FWMoveGen,SimpleHashTable,CountRecorder,
      FullWidthMoveProbability> mtdf_t;
    setUpTable(gs, mtdf_t::winValue(BLACK), 0, mtdf_t::winValue(WHITE));
    mtdf_t searcher(gs.state(), *table_ptr, *recorder_ptr);
    return searchWithSecondsForThisMove(gs, searcher, seconds);
  }
  ComputerPlayer* clone() const 
  {
    return cloneIt(*this); 
  }
};
#  endif
#  ifndef NDEBUG
/**
 * Á´ÉýÃµº÷ + PiecePair (debug)
 */
class FullWidthPairMtdf : public SearchPlayer
{
public:
  const Move searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<eval::PiecePairPieceEval,FWMoveGen,SimpleHashTable,SearchRecorder,
      FullWidthMoveProbability> mtdf_t;
    setUpTable(gs, mtdf_t::winValue(BLACK), 0, mtdf_t::winValue(WHITE));

    mtdf_t searcher(gs.state(), *checkmate_ptr, *table_ptr, *recorder_ptr);
    return searchWithSecondsForThisMove(gs, searcher, seconds);
  }
  ComputerPlayer* clone() const 
  {
    return cloneIt(*this); 
  }
};
#  else
/**
 * Á´ÉýÃµº÷ + PiecePair
 */
class FullWidthPairMtdf : public SearchPlayer
{
public:
  const Move searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<eval::PiecePairPieceEval,FWMoveGen,SimpleHashTable,CountRecorder,
      FullWidthMoveProbability> mtdf_t;
    setUpTable(gs, mtdf_t::winValue(BLACK), 0, mtdf_t::winValue(WHITE));

    mtdf_t searcher(gs.state(), *checkmate_ptr, *table_ptr, *recorder_ptr);
    return searchWithSecondsForThisMove(gs, searcher, seconds);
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
  const Move searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<PieceEval,StandardMoveGenerator,
      SimpleHashTable,SearchRecorder,RealizationProbability> mtdf_t;
    setUpTable(gs, 0);

    mtdf_t searcher(gs.state(), *checkmate_ptr, *table_ptr, *recorder_ptr);
    return SearchPlayer::searchWithSecondsForThisMove(gs, searcher, seconds);
  }
  ComputerPlayer* clone() const 
  {
    return cloneIt(*this); 
  }
};
#endif
#ifndef NDEBUG
/**
 * ¼Â¸½³ÎÎ¨Ãµº÷ + PiecePair (debug)
 */
class PairMtdfDebug : public SearchPlayer
{
public:
  const Move searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<eval::PiecePairPieceEval,StandardMoveGenerator,
      SimpleHashTable,SearchRecorder,RealizationProbability> mtdf_t;
    setUpTable(gs, 0);

    mtdf_t searcher(gs.state(), *checkmate_ptr, *table_ptr, *recorder_ptr);
    return SearchPlayer::searchWithSecondsForThisMove(gs, searcher, seconds);
  }
  ComputerPlayer* clone() const 
  {
    return cloneIt(*this); 
  }
};
#else
/**
 * ¼Â¸½³ÎÎ¨Ãµº÷ + PiecePair
 */
class PairMtdfPlayer : public SearchPlayer
{
public:
  const Move searchWithSecondsForThisMove(const GameState& gs, int seconds)
  {
    typedef MTDF<eval::PiecePairPieceEval,StandardMoveGenerator,
      SimpleHashTable,CountRecorder,RealizationProbability> mtdf_t;

    setUpTable(gs, 0);

    mtdf_t searcher(gs.state(), *checkmate_ptr, *table_ptr, *recorder_ptr);
    return SearchPlayer::searchWithSecondsForThisMove(gs, searcher, seconds);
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
    if (eval_type == std::string("pair"))
    {
#ifndef NDEBUG
      return new PairMtdfDebug();
#else
      return new PairMtdfPlayer();
#endif
    }
    else if (eval_type == std::string("progress"))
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
    if (eval_type == std::string("pair"))
    {
      return new FullWidthPlainMtdf();
    }
    else if (eval_type == std::string("piece"))
    {
      return new FullWidthPairMtdf();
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
