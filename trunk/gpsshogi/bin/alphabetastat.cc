#include "osl/search/alphaBeta.h"
#include "osl/search/alphaBeta.tcc"
#include "osl/search/searchRecorder.h"
#include "osl/search/simpleHashTable.h"
#include "osl/search/simpleHashRecord.h"
#include "osl/search/analyzer/tableAnalyzer.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/category/fWMoveGen.h"
#include "osl/record/csa.h"
#include "osl/evalHashEffectState.h"
#include "osl/compositEvalHashEffectState.h"
#include "osl/perfmon.h"
#include "osl/moveLogProb.h"
#include "osl/kanjiPrint.h"
#include "htmlPerformanceLog.h"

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
       << "[-o log-file=abstat.log] [-d log-margin=0] [-i iterative-deeepening-initial-limit=600] [-s iterative-deeepening-step=200] csa-filenames "
       << "[-p pairTableFilename=../data/sibling.pair] "
       << "[-n maximum-number-of-search-nodes] "
       << endl
       << "-C use captureCheckMoveGen\n"
       << "-c play continuously by self-play\n"
       << "-P use PiecePairEvalTable instead of PieceEval\n"
       << endl;
  cerr << "e.g. ./abstat -P -C -i 600 -s 200  -d 600 -a 3 -l 1600 -t 300 -L 1 -n 200000 ../data/www/tanase/2.csa\n";
  exit(1);
}

template <class AlphaBetaType, class State>
void processFile(const char *filename);

int searchLimit=2000;
const char *logFileName="abstat.log";
const char *pairTableFileName="../data/sibling.pair";
int tableSize=3000000;
int logMargin=0;
size_t goForward=0;
int hashLimit=1;
int numCorrect=0, numTotal=0;
int idInitialLimit = 600, idStep=200;
int maximumNumberOfSearchNodes = 1600000;
int numPrintBestMoves = 3;
bool selfPlay=false;

#ifdef USE_FULL_WIDTH
// Á´ÉýÃµº÷
typedef AlphaBeta<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,SearchRecorder,
	     FullWidthMoveProbability> AlphaBetaFullLog;
typedef AlphaBeta<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,CountRecorder,
	     FullWidthMoveProbability> AlphaBetaCount;
// Á´ÉýÃµº÷ + PiecePairEvalTable
typedef AlphaBeta<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,SearchRecorder> AlphaBetaPairFullLog;
typedef AlphaBeta<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,CountRecorder> AlphaBetaPairCount;
#endif
// ¥«¥Æ¥´¥ê
typedef AlphaBeta<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,SearchRecorder,RealizationProbability> AlphaBetaCaptureCheckFullLog;
typedef AlphaBeta<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> AlphaBetaCaptureCheckCount;
// ¥«¥Æ¥´¥ê + PiecePairEvalTable
typedef AlphaBeta<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,SearchRecorder,RealizationProbability> AlphaBetaPairCaptureCheckFullLog;
typedef AlphaBeta<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> AlphaBetaPairCaptureCheckCount;

boost::scoped_ptr<HtmlPerformanceLog> logger;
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
    if (! piecePairEvalTable.loadFromBinaryFile(pairTableFileName))
    {
      std::cerr << pairTableFileName << " read error\n";
      return 1;
    }
  }
  
  htmlFileName += ".html";
  logger.reset(new HtmlPerformanceLog(htmlFileName.c_str(), "alphabetastat"));

  for (int i=0; i<argc; ++i)
  {
#ifdef USE_FULL_WIDTH
    if (useCaptureCheck)
    {
#endif
      if (usePiecePair)
      {
	if (logMargin > 0)
	  processFile<AlphaBetaPairCaptureCheckFullLog,CompositEvalHashEffectState>(argv[i]);
	else
	  processFile<AlphaBetaPairCaptureCheckCount,CompositEvalHashEffectState>(argv[i]);
      }
      else
      {
	if (logMargin > 0)
	  processFile<AlphaBetaCaptureCheckFullLog,EvalHashEffectState>(argv[i]);
	else
	  processFile<AlphaBetaCaptureCheckCount,EvalHashEffectState>(argv[i]);
      }
#ifdef USE_FULL_WIDTH
    }
    else			// Á´ÉýÃµº÷
    {
      if (usePiecePair)
      {
	if (logMargin > 0)
	  processFile<AlphaBetaPairFullLog,CompositEvalHashEffectState>(argv[i]);
	else
	  processFile<AlphaBetaPairCount,CompositEvalHashEffectState>(argv[i]);
      }
      else
      {
	if (logMargin > 0)
	  processFile<AlphaBetaFullLog,EvalHashEffectState>(argv[i]);
	else
	  processFile<AlphaBetaCount,EvalHashEffectState>(argv[i]);
      }
    }
#endif
    std::cout << "performance " << numCorrect << " / " << numTotal << "\n";
  }
}

template <class AlphaBetaType, class State>
void processFile(const char *filename)
{
  static osl::SearchRecorder recorder(logFileName);
  KanjiPrint printer(std::cout);
  
  recorder.setLogMargin(logMargin);
  std::cout << "\n\nloading " << filename;

  CsaFile file(filename);
  SimpleState state = file.getInitialState();
  Record r = file.getRecord();
  const std::vector<osl::Move> moves=r.getMoves();

  MoveStack history;
  goForward = std::min(goForward, moves.size());
  for (unsigned int i=0; i<goForward; ++i)
  {
    history.push(moves[i]);
    state.doMove(moves[i]);
  }
  
  State eState(state);
  std::cout << " done\n";
  recorder.stream() << "\nTesting" << filename
		    << " with limit " << searchLimit 
		    << " tableSize " << tableSize << "\n"
		    << eState << "\n";
  Move bestMove;
  DualCheckMateSearcher<typename State::hash_state_t> checker;
  unsigned long long cycles;
  unsigned int nodes;

  do
  {
    SimpleHashTable table(tableSize,hashLimit);
    AlphaBetaType abSearcher(eState,checker,history,recorder,&table);
    clock_start();
    bestMove = abSearcher.computeBestMoveIteratively
      (searchLimit, idStep, idInitialLimit, maximumNumberOfSearchNodes);
    cycles = clock_stop();
    nodes = recorder.currentNodeCount()
#if 0
      + abSearcher.getCheckMateSearcher().black().getTotalNodeCount()
      + abSearcher.getCheckMateSearcher().white().getTotalNodeCount()
#endif
      ;
    clock_message(cycles, "search finished", nodes);

    std::cout << bestMove << "\n";
    const SimpleHashRecord *record = table.find(eState.getHash());
    if (record)
    {
      if (record->hasUpperBound(100))
	std::cout << "<= " << record->upperBound << "\n";
      if (record->hasLowerBound(100))
	std::cout << ">= " << record->lowerBound << "\n";
    }
    else
      std::cout << "value is not available\n";

    {
      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineTopLevel(eState, numPrintBestMoves);
    }
    
    if (bestMove != MOVE_INVALID)
    {
      eState.doMove(bestMove);
      history.push(bestMove);
      printer.print(eState);

      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineUpperBounds(eState, numPrintBestMoves);
    }
    else
      break;
  } while (selfPlay);
  
  if ((! selfPlay) && (goForward < moves.size()))
  {
    std::cout << " correct move: " << moves[goForward] << "\n";
    std::cout << "search result: " << bestMove << "\n";
    logger->record(basename(const_cast<char*>(filename)), 
		   moves[goForward], bestMove, nodes, cycles);
    if (bestMove == moves[goForward])
      ++numCorrect;
    ++numTotal;
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
