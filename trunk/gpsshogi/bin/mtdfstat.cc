#include "osl/captureEscapeMoveGen.h"
#include "osl/mtdf.h"
#include "osl/fullWidth.h"
#include "osl/captureCheckMoveGen.h"
#include "osl/kingEscapeMoves.h"
#include "osl/csa.h"
#include "osl/evalHashEffectState.h"
#include "osl/compositEvalHashEffectState.h"
#include "osl/otherMoveGen.h"
#include "osl/mtdfRecorder.h"
#include "osl/simpleHashTable.h"
#include "osl/perfmon.h"
#include "osl/moveLogProb.h"
#include "osl/rpMoveGen.h"
#include "osl/kanjiPrint.h"
#include "osl/tableAnalyzer.h"
#if 0
// O2 なら以下は不要
#  include "osl/fullWidth.tcc"
#  include "osl/eval.tcc"
#  include "osl/pieceEval.tcc"
#  include "osl/piecePairEval.tcc"
#  include "osl/numSimpleEffect.tcc"
#endif
// compositEval はまだ lib で instantiate していないので必要
#include "osl/captureCheckMoveGen.tcc"
#include "osl/captureEscapeMoveGen.tcc"
#include "osl/otherMoveGen.tcc"

#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-a num-analyze-moves=3] [-C] [-c] [-P num] [-f #moves] [-l search-limit=2000] [-L hash-limit=1500] [-t table-size=100 (*10000)] "
       << "[-o log-file=mtdfstat.log] [-d log-margin=500] [-i iterative-deeepening-initial-limit=500] [-s iterative-deeepening-step=500] csa-filenames "
       << "[-p pairTableFilename=../data/sibling.pair] "
       << "[-n maximum-number-of-search-nodes] "
       << endl
       << "-C use captureCheckMoveGen\n"
       << "-c play continuously by self-play\n"
       << "-P use PiecePairEvalTable instead of PieceEval\n"
       << endl;
  exit(1);
}

template <class MtdfType, class State>
void search(const char *filename);

int searchLimit=2000;
const char *logFileName="mtdfstat.log";
const char *pairTableFileName="../data/sibling.pair";
int tableSize=1000000;
int logMargin=500;
size_t goForward=0;
int hashLimit=1500;
int numCorrect=0, numTotal=0;
int idInitialLimit = 500, idStep=500;
int maximumNumberOfSearchNodes = 1600000;
int numPrintBestMoves = 3;
bool selfPlay=false;

// 全幅探索
typedef MTDF<EvalHashEffectState,FWMoveGen,SimpleHashTable,MtdfRecorder,
	     FullWidthMoveProbability> MtdfFullLog;
typedef MTDF<EvalHashEffectState,FWMoveGen,SimpleHashTable,MtdfCountRecorder,
	     FullWidthMoveProbability> MtdfCount;
// 全幅探索 + PiecePairEvalTable
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfRecorder> MtdfPairFullLog;
typedef MTDF<CompositEvalHashEffectState,FWMoveGen,
	     SimpleHashTable,MtdfCountRecorder> MtdfPairCount;
// カテゴリ
typedef MTDF<EvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves, 
	     CaptureCheckMoveGenerator,
	     CaptureEscapeMoveGenerator> MtdfCaptureCheckFullLog;
typedef MTDF<EvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckMoveGenerator,
	     CaptureEscapeMoveGenerator> MtdfCaptureCheckCount;
// カテゴリ + PiecePairEvalTable
typedef MTDF<CompositEvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckMoveGenerator,
	     CaptureEscapeMoveGenerator> MtdfPairCaptureCheckFullLog;
typedef MTDF<CompositEvalHashEffectState,OtherMoveGenerator,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves,
	     CaptureCheckMoveGenerator,
	     CaptureEscapeMoveGenerator> MtdfPairCaptureCheckCount;

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool useCaptureCheck = false;
  bool usePiecePair = false;
  extern char *optarg;
  extern int optind;
    
  char c;
  while ((c = getopt(argc, argv, "a:cCP:f:d:i:n:s:l:L:t:p:o:vh")) != EOF)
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
#ifdef DEBUG
      osl::CompositEval::pieceBias = atoi(optarg);
#endif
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
    if (useCaptureCheck)
    {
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
    }
    else			// 全幅探索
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
    std::cout << "performance " << numCorrect << " / " << numTotal << "\n";
  }
}

template <class MtdfType, class State>
void search(const char *filename)
{
  static osl::MtdfRecorder recorder(logFileName);
  KanjiPrint printer(std::cout);
  
  recorder.setLogMargin(logMargin);
  std::cerr << "\n\nloading " << filename;
  CsaFile file(filename);
  BitSimpleState state = file.getInitialState();
  Record r = file.getRecord();
  std::vector<osl::Move> moves=r.getMoves();
  goForward = std::min(goForward, moves.size());
  for (unsigned int i=0; i<goForward; ++i)
    state.doMove(moves[i]);
  
  NumEffectState neState(state);
  HashEffectState hState(neState);
  State eState(hState);
  std::cerr << " done\n";
  recorder.stream() << "\nTesting" << filename
		    << " with limit " << searchLimit 
		    << " tableSize " << tableSize << "\n"
		    << eState << "\n";
  Move lastMove = (goForward ? moves[goForward-1] : MOVE_INVALID);
  Move bestMove;
  do
  {
    SimpleHashTable table(tableSize,hashLimit);
    MtdfType mtdfSearcher(eState,recorder,&table);
    clock_start();
    bestMove = mtdfSearcher.computeBestMoveIteratively
      (searchLimit, lastMove,idStep,idInitialLimit, maximumNumberOfSearchNodes);
    clock_stop("search finished",1);
    std::cout << bestMove << "\n";
    int lowerBound, upperBound;
    const MtdfTable::ResultType result 
      = table.isRecorded(eState.getHash(), 100, lowerBound, upperBound);
    if (result & MtdfTable::UpperBound)
      std::cout << "<= " << upperBound << "\n";
    if (result & MtdfTable::LowerBound)
      std::cout << ">= " << lowerBound << "\n";
    if (! result)
      std::cout << "value is not available\n";
    {
      TableAnalyzer analyzer(table);
      analyzer.examineTopLevel(eState, numPrintBestMoves);
    }
    
    if (bestMove != MOVE_INVALID)
    {
      eState.doMove(bestMove);
      lastMove = bestMove;
      printer.print(eState);

      TableAnalyzer analyzer(table);
      analyzer.examineUpperBounds(eState, numPrintBestMoves);
    }
    else
      break;
  } while (selfPlay);
  
  if ((! selfPlay) && (goForward < moves.size()))
  {
    std::cout << " correct move: " << moves[goForward] << "\n";
    std::cout << "search result: " << bestMove << "\n";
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
