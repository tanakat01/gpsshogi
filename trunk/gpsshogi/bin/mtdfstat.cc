#include "osl/search/mtdf.h"
#include "osl/search/mtdf.tcc"
#include "osl/search/nullWindowSearch.tcc"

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
#include "osl/state/evalHashEffectState.h"
#include "osl/state/compositEvalHashEffectState.h"
#include "osl/moveLogProb.h"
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
  cerr << "Usage: " << prog << " [-a num-analyze-moves=3] [-C] [-c] [-P] [-f #moves] [-l search-limit=2000] [-L hash-limit=-6] [-t table-size=500 (*10000)] "
       << "[-o log-file=mtdfstat.log] [-d log-margin=0] "
       << "[-i iterative-deeepening-initial-limit=600] [-s iterative-deeepening-step=200] "
       << "[-p pairTableFilename=../data/sibling.pair] "
       << "[-n maximum-number-of-search-nodes] [-D dot-limit] "
       << "[-S seconds=120] "
       << "csa-filenames" << endl
       << "-C use captureCheckMoveGen\n"
       << "-c play continuously by self-play\n"
       << "-P use PiecePairEvalTable instead of PieceEval\n"
       << endl;
  cerr << "e.g. ./mtdfstat -P -C -i 600 -s 200  -d 600 -a 3 -l 1600 -t 600 -L 0 -n 200000 ../data/www/tanase/2.csa\n";
  exit(1);
}

template <class MtdfType, class State>
void processFile(const char *filename);

int searchLimit=2000;
const char *logFileName="mtdfstat.log";
const char *dotFileName="mtdfstat.dot";
const char *pairTableFileName="../data/sibling.pair";
int tableSize=5000000;
int logMargin=0;
int dotLimit=0;
size_t goForward=0;
int hashLimit=-5;
int numCorrect=0, numTotal=0;
int idInitialLimit = 600, idStep=200;
int maximumNumberOfSearchNodes = 1600000;
int numPrintBestMoves = 3;
int seconds = 120;
bool selfPlay=false;

#ifdef USE_FULL_WIDTH
// Á´ÉýÃµº÷
#  ifndef NDEBUG
typedef MTDF<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,SearchRecorder,
	     FullWidthMoveProbability> Mtdf;
#  else
typedef MTDF<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,CountRecorder,
	     FullWidthMoveProbability> Mtdf;
#  endif
// Á´ÉýÃµº÷ + PiecePairEvalTable
#  ifndef NDEBUG
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,SearchRecorder> MtdfPair;
#  else
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,CountRecorder> MtdfPair;
#  endif
#endif
// ¥«¥Æ¥´¥ê
#ifndef NDEBUG
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,SearchRecorder,RealizationProbability> MtdfCaptureCheck;
#else 
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> MtdfCaptureCheck;
#endif
// ¥«¥Æ¥´¥ê + PiecePairEvalTable
#ifndef NDEBUG
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,SearchRecorder,RealizationProbability> MtdfPairCaptureCheck;
#else
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> MtdfPairCaptureCheck;
#endif

boost::scoped_ptr<HtmlPerformanceLog> logger;
int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool useCaptureCheck = false;
  bool usePiecePair = false;
  std::string htmlFileName = "mtdfstat";

  extern char *optarg;
  extern int optind;
    
  char c;
  while ((c = getopt(argc, argv, "a:cCD:Pf:d:i:n:s:S:l:L:t:p:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'a':	numPrintBestMoves = atoi(optarg);
      break;
    case 'c':	selfPlay = true;
      break;
    case 'C':	useCaptureCheck = true;
      break;
    case 'd':	logMargin = atoi(optarg);
      break;
    case 'D':	dotLimit = atoi(optarg);
      break;
    case 'f':	goForward = atoi(optarg);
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
    case 'S':	seconds = atoi(optarg);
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
    if (! eval::Piece_Pair_Eval_Table.loadFromBinaryFile(pairTableFileName))
    {
      std::cerr << pairTableFileName << " read error\n";
      return 1;
    }
  }
  
  htmlFileName += ".html";
  logger.reset(new HtmlPerformanceLog(htmlFileName.c_str(), "mtdfstat"));

  for (int i=0; i<argc; ++i)
  {
#ifdef USE_FULL_WIDTH
    if (useCaptureCheck)
    {
#endif
      if (usePiecePair)
      {
	processFile<MtdfPairCaptureCheck,CompositEvalHashEffectState>(argv[i]);
      }
      else
      {
	processFile<MtdfCaptureCheck,EvalHashEffectState>(argv[i]);
      }
#ifdef USE_FULL_WIDTH
    }
    else			// Á´ÉýÃµº÷
    {
      if (usePiecePair)
      {
	processFile<MtdfPair,CompositEvalHashEffectState>(argv[i]);
      }
      else
      {
	processFile<Mtdf,EvalHashEffectState>(argv[i]);
      }
    }
#endif
    std::cout << "performance " << numCorrect << " / " << numTotal << "\n";
  }
}

template <class MtdfType, class State>
void processFileMain(const char *filename);
template <class MtdfType, class State>
void processFile(const char *filename)
{
  try
  {
    processFileMain<MtdfType,State>(filename);
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    throw;
  }
  catch (...)
  {
    std::cerr << "unkown exception\n";
    throw;
  }
}

template <class MtdfType, class State>
void processFileMain(const char *filename)
{
  static osl::SearchRecorder recorder(logFileName);
  record::KanjiPrint printer(std::cout);
  
  recorder.setLogMargin(logMargin);
  std::cout << "\n\nloading " << filename;
  CsaFile file(filename);
  SimpleState state = file.getInitialState();
  Record r = file.getRecord();
  vector<osl::Move> moves=r.getMoves();
  goForward = std::min(goForward, moves.size());
  for (unsigned int i=0; i<goForward; ++i)
    ApplyMoveOfTurn::doMove(state, moves[i]);
  
  State eState(state);
  std::cout << " done\n";
  recorder.stream() << "\nTesting" << filename
		    << " with limit " << searchLimit 
		    << " tableSize " << tableSize << "\n"
		    << eState << "\n";
  Move lastMove = (goForward ? moves[goForward-1] : Move::PASS());
  Move bestMove;
  unsigned long long cycles;
  unsigned int nodes;

  do
  {
    SimpleHashTable table(tableSize,hashLimit,true);
    MtdfType mtdfSearcher(eState,table,recorder);
    misc::RealTime timer(seconds);
    misc::PerfMon clock;
    bestMove = mtdfSearcher.computeBestMoveIteratively
      (searchLimit, lastMove,idStep,idInitialLimit, maximumNumberOfSearchNodes,
       timer);
    cycles = clock.stop();
    nodes = recorder.currentNodeCount()
#if 0
      + mtdfSearcher.getCheckmateSearcher().black().getTotalNodeCount()
      + mtdfSearcher.getCheckmateSearcher().white().getTotalNodeCount()
#endif
      ;
    misc::PerfMon::message(cycles, "search finished", nodes);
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

    if (numPrintBestMoves)
    {
      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineTopLevel(eState, numPrintBestMoves);
    }
    if (dotLimit) 
    {
      std::ofstream os(dotFileName);
      search::analyzer::DotAnalyzerProof analyzer(table, os);
      if ((! selfPlay) && (goForward < moves.size()))
      {
	analyzer.analyze(eState.getHash(), dotLimit,
			 &moves[goForward], &moves[moves.size()]);
      }
      else
      {
	analyzer.analyze(eState.getHash(), dotLimit);
      }
    }
    
    if (numPrintBestMoves)
    {
      if (bestMove == Move::PASS())	
	break;
      ApplyMoveOfTurn::doMove(eState, bestMove);
      lastMove = bestMove;
      printer.print(eState);

      TableAnalyzer analyzer(table,std::cout);
      analyzer.examineUpperBounds(eState, numPrintBestMoves);
    }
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
