#include "osl/mtdf.h"
#include "osl/fullWidth.h"
#include "osl/captureCheckMoveGen.h"
#include "osl/kingEscapeMoves.h"
#include "osl/csa.h"
#include "osl/evalHashEffectState.h"
#include "osl/pairEvalHashEffectState.h"
#include "osl/mtdfRecorder.h"
#include "osl/simpleHashTable.h"
#include "osl/perfmon.h"
#include "osl/moveLogProb.h"
#include "osl/rpMoveGen.h"
// lib を最適化つきでコンパイルすると消えてしまうメソッドがあるのでやむなくinclude
#include "osl/fullWidth.tcc"
#include "osl/eval.tcc"
#include "osl/pieceEval.tcc"
#include "osl/numSimpleEffect.tcc"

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
  cerr << "Usage: " << prog << " [-C] [-P] [-f #moves] [-l search-limit=2000] [-L hash-limit=1500] [-t table-size=100 (*10000)] "
       << "[-o log-file=mtdfstat.log] [-d log-margin=500] [-i iterative-deeepening-initial-limit=500] [-s iterative-deeepening-step=500] csa-filenames"
       << endl
       << "-C use captureCheckMoveGen\n"
       << "-P use PiecePairEvalTable instead of PieceEval\n"
       << endl;
  exit(1);
}

template <class MtdfType, class State>
void search(const char *filename);

int searchLimit=2000;
const char *logFileName="mtdfstat.log";
int tableSize=1000000;
int logMargin=500;
size_t goForward=0;
int hashLimit=1500;
int numCorrect=0, numTotal=0;
int idInitialLimit = 500, idStep=500;

// 全幅探索
typedef MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState>,SimpleHashTable,MtdfRecorder,
	     FullWidthMoveProbability> MtdfFullLog;
typedef MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState>,SimpleHashTable,MtdfCountRecorder,
	     FullWidthMoveProbability> MtdfCount;
// 全幅探索 + PiecePairEvalTable
typedef MTDF<PairEvalHashEffectState,FWMoveGen<PairEvalHashEffectState>,
	     SimpleHashTable,MtdfRecorder> MtdfPairFullLog;
typedef MTDF<PairEvalHashEffectState,FWMoveGen<PairEvalHashEffectState>,
	     SimpleHashTable,MtdfCountRecorder> MtdfPairCount;
// カテゴリ
typedef MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState>,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves<EvalHashEffectState>,
	     CaptureCheckAction<EvalHashEffectState> > MtdfCaptureCheckFullLog;
typedef MTDF<EvalHashEffectState,FWMoveGen<EvalHashEffectState>,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves<EvalHashEffectState>,
	     CaptureCheckAction<EvalHashEffectState> > MtdfCaptureCheckCount;
// カテゴリ + PiecePairEvalTable
typedef MTDF<PairEvalHashEffectState,FWMoveGen<PairEvalHashEffectState>,
	     SimpleHashTable,MtdfRecorder,RealizationProbability,
	     KingEscapeMoves<PairEvalHashEffectState>,
	     CaptureCheckAction<PairEvalHashEffectState> > MtdfPairCaptureCheckFullLog;
typedef MTDF<PairEvalHashEffectState,FWMoveGen<PairEvalHashEffectState>,
	     SimpleHashTable,MtdfCountRecorder,RealizationProbability,
	     KingEscapeMoves<PairEvalHashEffectState>,
	     CaptureCheckAction<PairEvalHashEffectState> > MtdfPairCaptureCheckCount;

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  bool useCaptureCheck = false;
  bool usePiecePair = false;
  extern char *optarg;
  extern int optind;
    
  char c;
  while ((c = getopt(argc, argv, "CPf:d:i:s:l:L:t:o:vh")) != EOF)
  {
    switch(c)
    {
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
    case 't':	tableSize = atoi(optarg)*10000;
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

  for (int i=0; i<argc; ++i)
  {
    if (useCaptureCheck)
    {
      if (usePiecePair)
      {
	if (logMargin > 0)
	  search<MtdfPairCaptureCheckFullLog,PairEvalHashEffectState>(argv[i]);
	else
	  search<MtdfPairCaptureCheckCount,PairEvalHashEffectState>(argv[i]);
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
	  search<MtdfPairFullLog,PairEvalHashEffectState>(argv[i]);
	else
	  search<MtdfPairCount,PairEvalHashEffectState>(argv[i]);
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
  
  recorder.setLogMargin(logMargin);
  std::cerr << "\n\nloading " << filename;
  CsaFile file(filename);
  BitSimpleState state = file.getInitialState();
  Record r = file.getRecord();
  std::vector<osl::Move> moves=r.getMoves();
  for (int i=0; i<std::min(goForward, moves.size()); ++i)
    state.doMove(moves[i]);
  
  NumEffectState neState(state);
  HashEffectState hState(neState);
  State eState(hState);
  std::cerr << " done\n";
  recorder.stream() << "\nTesting" << filename
		    << " with limit " << searchLimit 
		    << " tableSize " << tableSize << "\n"
		    << eState << "\n";
  
  SimpleHashTable table(tableSize,hashLimit);
  MtdfType mtdfSearcher(eState,recorder,&table);
  const Move lastMove = (goForward ? moves[goForward-1] : MOVE_INVALID);
  const Move bestMove = mtdfSearcher.computeBestMoveIteratively(searchLimit,lastMove,idStep,idInitialLimit);
  std::cout << bestMove << "\n";
  int value;
  clock_start();
  clock_stop("search finished",1);
  const MtdfTable::ResultType result = table.isRecorded(eState.getHash(), 0, value);
  switch (result)
  {
  case MtdfTable::UpperBound:
    std::cout << "<= " << value << "\n";
    break;
  case MtdfTable::LowerBound:
    std::cout << ">= " << value << "\n";
    break;
  case MtdfTable::NotFound:
    std::cout << "value is not available\n";
  }
  if (goForward < moves.size())
  {
    std::cout << " correct move: " << moves[goForward] << "\n";
    std::cout << "search result: " << bestMove << "\n";
    if (bestMove == moves[goForward])
      ++numCorrect;
  }
  ++numTotal;
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
