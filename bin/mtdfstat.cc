#include "osl/category/standardMoveGenerator.h"
#include "osl/category/fWMoveGen.h"
#ifdef NDEBUG
// guard against optimization out
// #  include "osl/category/categoryListUtil.tcc"
// #  include "osl/category/classify.tcc"
#endif
#include "osl/mtdf.h"
#include "osl/mtdf.tcc"
#include "osl/csa.h"
#include "osl/evalHashEffectState.h"
#include "osl/compositEvalHashEffectState.h"
#include "osl/mtdfRecorder.h"
#include "osl/simpleHashTable.h"
#include "osl/simpleHashRecord.h"
#include "osl/perfmon.h"
#include "osl/moveLogProb.h"
#include "osl/kanjiPrint.h"
#include "osl/tableAnalyzer.h"

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-a num-analyze-moves=3] [-C] [-c] [-P] [-f #moves] [-l search-limit=1400] [-L hash-limit=1] [-t table-size=300 (*10000)] "
       << "[-o log-file=mtdfstat.log] [-d log-margin=0] [-i iterative-deeepening-initial-limit=600] [-s iterative-deeepening-step=200] csa-filenames "
       << "[-p pairTableFilename=../data/sibling.pair] "
       << "[-n maximum-number-of-search-nodes] "
       << endl
       << "-C use captureCheckMoveGen\n"
       << "-c play continuously by self-play\n"
       << "-P use PiecePairEvalTable instead of PieceEval\n"
       << endl;
  cerr << "e.g. ./mtdfstat -P -C -i 600 -s 200  -d 600 -a 3 -l 1600 -t 300 -L 1 -n 200000 ../data/www/tanase/2.csa\n";
  exit(1);
}

struct HtmlPerformanceLog
{
  std::ofstream os;
  HtmlPerformanceLog(const char *filename, const char *title)
    : os(filename)
  {
    os << "<html><head><title>" << title << "</title></head>\n<body>\n";
    os << "<table border=1>\n";
    os << "<tr><td></td><td>search result</td><td>correct move</td><td>cycles</td></tr>\n";
  }
  ~HtmlPerformanceLog()
  {
    os << "</table>\n";
    os << "</body>\n";
  }
  void record(const char *name, Move correctMove, Move result, 
	      unsigned long long clocks)
  {
    os << "<tr><td>" << name << "</td><td>";
    if (correctMove == result)
      os << "OK";
    else
    {
      csaShow(os, result);
    }
    os << "</td><td>";
    csaShow(os, correctMove);
    os << "</td>\n\t<td>" << clocks << "</td></tr>\n";
  }
};


template <class MtdfType, class State>
void search(const char *filename);

int searchLimit=2000;
const char *logFileName="mtdfstat.log";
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
typedef MTDF<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfRecorder,
	     FullWidthMoveProbability> MtdfFullLog;
typedef MTDF<EvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfCountRecorder,
	     FullWidthMoveProbability> MtdfCount;
// Á´ÉýÃµº÷ + PiecePairEvalTable
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfRecorder> MtdfPairFullLog;
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfCountRecorder> MtdfPairCount;
#endif
// ¥«¥Æ¥´¥ê
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability> MtdfCaptureCheckFullLog;
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability> MtdfCaptureCheckCount;
// ¥«¥Æ¥´¥ê + PiecePairEvalTable
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability> MtdfPairCaptureCheckFullLog;
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability> MtdfPairCaptureCheckCount;

HtmlPerformanceLog logger("mtdfstat.html", "mtdfstat");
int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool useCaptureCheck = false;
  bool usePiecePair = false;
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
    if (! piecePairEvalTable.loadFromBinaryFile(pairTableFileName))
    {
      std::cerr << pairTableFileName << " read error\n";
      return 1;
    }

  for (int i=0; i<argc; ++i)
  {
#ifdef USE_FULL_WIDTH
    if (useCaptureCheck)
    {
#endif
      if (usePiecePair)
      {
	if (logMargin > 0)
	  search<MtdfPairCaptureCheckFullLog,CompositEvalHashEffectState>(argv[i]);
	else
	  search<MtdfPairCaptureCheckCount,CompositEvalHashEffectState>(argv[i]);
      }
      else
      {
	if (logMargin > 0)
	  search<MtdfCaptureCheckFullLog,EvalHashEffectState>(argv[i]);
	else
	  search<MtdfCaptureCheckCount,EvalHashEffectState>(argv[i]);
      }
#ifdef USE_FULL_WIDTH
    }
    else			// Á´ÉýÃµº÷
    {
      if (usePiecePair)
      {
	if (logMargin > 0)
	  search<MtdfPairFullLog,CompositEvalHashEffectState>(argv[i]);
	else
	  search<MtdfPairCount,CompositEvalHashEffectState>(argv[i]);
      }
      else
      {
	if (logMargin > 0)
	  search<MtdfFullLog,EvalHashEffectState>(argv[i]);
	else
	  search<MtdfCount,EvalHashEffectState>(argv[i]);
      }
    }
#endif
    std::cout << "performance " << numCorrect << " / " << numTotal << "\n";
  }
}

template <class MtdfType, class State>
void search(const char *filename)
{
  static osl::MtdfRecorder recorder(logFileName);
  KanjiPrint printer(std::cout);
  
  recorder.setLogMargin(logMargin);
  std::cout << "\n\nloading " << filename;
  CsaFile file(filename);
  BitSimpleState state = file.getInitialState();
  Record r = file.getRecord();
  std::vector<osl::Move> moves=r.getMoves();
  goForward = std::min(goForward, moves.size());
  for (unsigned int i=0; i<goForward; ++i)
    state.doMove(moves[i]);
  
  State eState(state);
  std::cout << " done\n";
  recorder.stream() << "\nTesting" << filename
		    << " with limit " << searchLimit 
		    << " tableSize " << tableSize << "\n"
		    << eState << "\n";
  Move lastMove = (goForward ? moves[goForward-1] : MOVE_INVALID);
  Move bestMove;
  unsigned long long cycles;
  do
  {
    SimpleHashTable table(tableSize,hashLimit);
    MtdfType mtdfSearcher(eState,recorder,&table);
    clock_start();
    bestMove = mtdfSearcher.computeBestMoveIteratively
      (searchLimit, lastMove,idStep,idInitialLimit, maximumNumberOfSearchNodes);
    cycles = clock_stop();
    clock_message(cycles, "search finished",recorder.currentNodeCount()
#if 0
      + mtdfSearcher.getCheckMateSearcher().black().getTotalNodeCount()
      + mtdfSearcher.getCheckMateSearcher().white().getTotalNodeCount()
#endif
      );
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
      lastMove = bestMove;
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
    logger.record(filename, moves[goForward], bestMove, cycles);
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
