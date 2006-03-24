#include "osl/search/alphaBeta.h"
#include "osl/search/alphaBeta.tcc"
#include "osl/search/plainNullWindowSearch.tcc"
#include "osl/search/quiescenceSearch.tcc"
#include "osl/search/quiescenceWindow.tcc"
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
#include "osl/eval/ppair/piecePairPieceEval.h"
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

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-a num-analyze-moves=3] [-C] [-c] [-P] [-f #moves] [-l search-limit=1400] [-L hash-limit=1] [-t table-size=300 (*10000)] "
       << "[-o log-file=abstat.log] [-d log-margin=0] [-i iterative-deeepening-initial-limit=400] [-s iterative-deeepening-step=200] csa-filenames "
       << "[-p pairTableFilename=../data/sibling.pair] "
       << "[-n maximum-number-of-search-nodes] "
       << endl
       << "-C use captureCheckMoveGen\n"
       << "-c play continuously by self-play\n"
       << "-P use PiecePairEvalTable instead of PieceEval\n"
       << endl;
  cerr << "e.g. ./abstat -P -C -i 400 -s 200  -d 600 -a 3 -l 1600 -t 300 -L 1 -n 200000 ../data/www/tanase/2.csa\n";
  exit(1);
}

template <class AlphaBetaType>
void processFile(const char *filename);

int searchLimit=2000;
const char *logFileName="abstat.log";
const char *pairTableFileName="../data/sibling.pair";
int tableSize=3000000;
int logMargin=0;
size_t goForward=0;
int hashLimit=-5;
int numCorrect=0, numTotal=0;
int idInitialLimit = 400, idStep=200;
int maximumNumberOfSearchNodes = 1600000;
int numPrintBestMoves = 3;
bool selfPlay=false;

#ifdef USE_FULL_WIDTH
// Á´ÉýÃµº÷
#  ifndef NDEBUG
typedef AlphaBeta<PieceEval,FWMoveGen,SimpleHashTable,SearchRecorder,
		  FullWidthMoveProbability> AlphaBeta;
#  else
typedef AlphaBeta<PieceEval,FWMoveGen,SimpleHashTable,CountRecorder,
		  FullWidthMoveProbability> AlphaBeta;
#  endif
// Á´ÉýÃµº÷ + PiecePairEvalTable
#  ifndef NDEBUG
typedef AlphaBeta<eval::PiecePairPieceEval,FWMoveGen,SimpleHashTable,SearchRecorder,
		  FullWidthMoveProbability> AlphaBetaPair;
#  else
typedef AlphaBeta<eval::PiecePairPieceEval,FWMoveGen,SimpleHashTable,CountRecorder,
		  FullWidthMoveProbability> AlphaBetaPair;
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
// ¥«¥Æ¥´¥ê + PiecePairEvalTable
#ifndef NDEBUG
typedef AlphaBeta<eval::PiecePairPieceEval,StandardMoveGenerator,
		  SimpleHashTable,SearchRecorder,RealizationProbability> AlphaBetaPairCaptureCheck;
#else
typedef AlphaBeta<eval::PiecePairPieceEval,StandardMoveGenerator,
		  SimpleHashTable,CountRecorder,RealizationProbability> AlphaBetaPairCaptureCheck;
#endif

boost::scoped_ptr<misc::log::HtmlPerformanceLog> logger;
int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool useCaptureCheck = false;
  bool usePiecePair = false;
  std::string htmlFileName = "alphabetastat";
  extern char *optarg;
  extern int optind;
    
  char c;
  while ((c = getopt(argc, argv, "a:cCPf:d:i:n:s:l:L:t:p:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'a':	numPrintBestMoves = atoi(optarg);
      break;
    case 'c':	selfPlay = true;
      break;
    case 'C':	useCaptureCheck = true;
      break;
    case 'f':	goForward = atoi(optarg);
      break;
    case 'd':	logMargin = atoi(optarg);
      break;
    case 'i':	idInitialLimit = atoi(optarg);
      break;
    case 's':	idStep = atoi(optarg);
      break;
    case 'l':	searchLimit = atoi(optarg);
      htmlFileName += optarg;
      break;
    case 'L':	hashLimit = atoi(optarg);
      break;
    case 'n':	maximumNumberOfSearchNodes = atoi(optarg);
      break;
    case 't':	tableSize = atoi(optarg)*10000;
      break;
    case 'p':	pairTableFileName = optarg;
      break;
    case 'o':	logFileName = optarg;
      break;
    case 'P':	usePiecePair = true;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (argc < 1))
    usage(program_name);

  if (usePiecePair)
  {
    if (! eval::PiecePairRawEval::setUp(pairTableFileName))
    {
      std::cerr << pairTableFileName << " read error\n";
      return 1;
    }
  }
  
  htmlFileName += ".html";
  logger.reset(new misc::log::HtmlPerformanceLog(htmlFileName.c_str(), "alphabetastat"));

  for (int i=0; i<argc; ++i)
  {
#ifdef USE_FULL_WIDTH
    if (useCaptureCheck)
    {
#endif
      if (usePiecePair)
      {
	processFile<AlphaBetaPairCaptureCheck>(argv[i]);
      }
      else
      {
	processFile<AlphaBetaCaptureCheck>(argv[i]);
      }
#ifdef USE_FULL_WIDTH
    }
    else			// Á´ÉýÃµº÷
    {
      if (usePiecePair)
      {
	processFile<AlphaBetaPair>(argv[i]);
      }
      else
      {
	processFile<AlphaBeta>(argv[i]);
      }
    }
#endif
    std::cout << "performance " << numCorrect << " / " << numTotal << "\n";
  }
}

template <class AlphaBetaType>
void processFile(const char *filename)
{
  static osl::SearchRecorder recorder(logFileName);
  record::KanjiPrint printer(std::cout);
  
  recorder.setLogMargin(logMargin);
  std::cout << "\n\nloading " << filename;

  CsaFile file(filename);
  SimpleState sstate = file.getInitialState();
  Record r = file.getRecord();
  const vector<osl::Move> moves=r.getMoves();

  MoveStack history;
  goForward = std::min(goForward, moves.size());
  for (unsigned int i=0; i<goForward; ++i)
  {
    history.push(moves[i]);
    ApplyMoveOfTurn::doMove(sstate, moves[i]);
  }
  
  HashEffectState state(sstate);
  std::cout << " done\n";
  recorder.stream() << "\nTesting" << filename
		    << " with limit " << searchLimit 
		    << " tableSize " << tableSize << "\n"
		    << state << "\n";
  Move bestMove;
  DualCheckmateSearcher<> checker;
  unsigned long long cycles;
  unsigned int nodes;
  int depth = 0;

  do
  {
    SimpleHashTable table(tableSize,hashLimit);
    table.setVerbose(true);
    AlphaBetaType abSearcher(state,checker,&table,recorder);
    abSearcher.setHistory(history);
    misc::PerfMon clock;
    bestMove = abSearcher.computeBestMoveIteratively
      (searchLimit, idStep, idInitialLimit, maximumNumberOfSearchNodes);
    cycles = clock.stop();
    nodes = recorder.nodeCount() + recorder.quiescenceCount();

    misc::PerfMon::message(cycles, "search ", nodes);
    misc::PerfMon::message(cycles, "search+checkmate ", 
			   nodes + recorder.checkmateCount());

    std::cout << bestMove << "\n";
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
      analyzer.examineTopLevel(state.getHash(), numPrintBestMoves);
    }
    
    if (bestMove.isNormal())
    {
      ApplyMoveOfTurn::doMove(state, bestMove);
      history.push(bestMove);
      printer.print(state);

      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineUpperBounds(state.getHash(), numPrintBestMoves);
    }
    else
      break;
  } while (selfPlay);
  
  if ((! selfPlay) && (goForward < moves.size()))
  {
    std::cout << " correct move: " << moves[goForward] << "\n";
    std::cout << "search result: " << bestMove << "\n";
    logger->record(basename(const_cast<char*>(filename)), 
		   moves[goForward], bestMove, nodes, cycles, depth);
    if (bestMove == moves[goForward])
      ++numCorrect;
    ++numTotal;
  }
}

#if 0
/* ------------------------------------------------------------------------- */
    /**
     * PiecePairEval ¤ò»È¤¦¤â¤Î
     */
    class PairAlphaBetaPlayer : public SearchPlayer
    {
    public:
      PairAlphaBetaPlayer();
      ~PairAlphaBetaPlayer();
      const Move searchWithSecondsForThisMove(const GameState&, int seconds);
    };

osl::game_playing::
PairAlphaBetaPlayer::PairAlphaBetaPlayer()
{
}

osl::game_playing::
PairAlphaBetaPlayer::~PairAlphaBetaPlayer()
{
}


const osl::Move osl::game_playing::
PairAlphaBetaPlayer::searchWithSecondsForThisMove(const GameState& gs, int seconds)
{
  typedef AlphaBeta<eval::PiecePairPieceEval,StandardMoveGenerator,
    SimpleHashTable,CountRecorder,RealizationProbability> searcher_t;

  setUpTable(gs, 0);

  DualCheckmateSearcher<> checker(total_checkmate_limit);
  searcher_t searcher(gs.state(), checker, 
		      table_ptr.get(), *recorder_ptr);
  return SearchPlayer::searchWithSecondsForThisMove(gs, searcher, seconds);
}
#endif

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
