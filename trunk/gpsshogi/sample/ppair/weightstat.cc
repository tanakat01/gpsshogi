// weightstat.cc
// 棋譜を眺めて評価関数を評価する
#include "osl/ppair/captureAnnotations.h"
#include "osl/record/kisen.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/effectUtil.h"
#include "osl/moveVector.h"
#include "osl/pieceEval.h"
#include "osl/progress.h"
#include "osl/stat/histogram.h"
#include "osl/stat/average.h"
#include <boost/scoped_ptr.hpp>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games] "
       << " [-m min] [-M max] [-S skip-first-n-matches] "
       << " [-w weights.dat] \n"
       << " -q annotation-file-name\n"
       << endl;
  exit(1);
}


using namespace osl;
using namespace osl::ppair;

int progressMin = 0;
int progressMax = 10000;
const char *annotationFileName = 0;
bool ignoreHotMove = true;

typedef NumEffectState state_t;

class RecordTest
{
public:
  virtual ~RecordTest()
  {
  }
  virtual void processRecord(const std::vector<Move>& moves, 
			     const CaptureAnnotations& annotations) = 0;
};

/**
 * 棋譜の指手の前後で評価値がプレイヤにとって好転しているかどうかをテスト
 */
class ParentTest : public RecordTest
{
  double numSuccess, numTotal;
public:
  ParentTest() : numSuccess(0), numTotal(0)
  {
  }
  ~ParentTest()
  {
    std::cout << "success " << numSuccess << " total " << numTotal << "\n"
	      << "ratio " << numSuccess/numTotal << "\n";
  }
  void processRecord(const std::vector<Move>& moves, 
		     const CaptureAnnotations& annotations);
};
void ParentTest::
processRecord(const std::vector<Move>& moves, 
	      const CaptureAnnotations& annotations)
{
  NumEffectState state((BitSimpleState(HIRATE)));
  Progress progress(state);
  PiecePairEval ev(state);
  for (size_t i=0; i<moves.size(); ++i)
  {
    const Player turn = state.getTurn();
    const int prevVal = ev.getVal();
    ApplyMoveOfTurn::doMove(ev, state, moves[i]);
    
    if (EffectUtil::isKingInCheck(alt(turn), state)
	|| (! state.isValidMove(moves[i]))) 
    {
      std::cerr << "e"; // eState;
      break;
    }
    if (progress.getVal() < progressMin)
      goto next;
    if (progress.getVal() >= progressMax)
      break;
    if (annotationFileName && annotations.isTerminal(i))
      break;
    if (annotationFileName && ignoreHotMove && annotations.getAnnotation(i))
      goto next;
    
    if (playerToMul(turn)*(ev.getVal() - prevVal) > 0)
      ++numSuccess;
    ++numTotal;
  next:
    ApplyMoveOfTurn::doMove(progress, state, moves[i]);
    state.doMove(moves[i]);
  }
}

/**
 * 棋譜の指手が全体の何番目にくるかをテスト
 */
class OrderTest : public RecordTest
{
  stat::Average average;
public:
  ~OrderTest()
  {
    std::cout << average.getAverage() << "\n";
  }
  void processRecord(const std::vector<Move>& moves, 
		     const CaptureAnnotations& annotations);
  /** recorded が何番目に高得点だったかを返す */
  int getOrder(NumEffectState& state, Move recorded);
};

int OrderTest::getOrder(NumEffectState& state, Move recorded)
{
  // GenerateAllMoves
  // QuiescenceGenerator
  // std::map<int,Move> MoveOrder;
  return 0;
}

void OrderTest::processRecord(const std::vector<Move>& moves, 
			      const CaptureAnnotations& annotations)
{
  NumEffectState state((BitSimpleState(HIRATE)));
  Progress progress(state);
  PiecePairEval ev(state);
  for (size_t i=0; i<moves.size(); ++i)
  {
    const Player turn = state.getTurn();
    const int prevVal = ev.getVal();
    ApplyMoveOfTurn::doMove(ev, state, moves[i]);
    
    if (EffectUtil::isKingInCheck(alt(turn), state)
	|| (! state.isValidMove(moves[i]))) 
    {
      std::cerr << "e"; // eState;
      break;
    }
    if (progress.getVal() < progressMin)
      goto next;
    if (progress.getVal() >= progressMax)
      break;
    if (annotationFileName && annotations.isTerminal(i))
      break;
    if (annotationFileName && ignoreHotMove && annotations.getAnnotation(i))
      goto next;
    
    {
      const int order = getOrder(state, moves[i]);
      average.add(order);
    }
    
  next:
    ApplyMoveOfTurn::doMove(progress, state, moves[i]);
    state.doMove(moves[i]);
  }
}

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  const char *input_filename = "weights.txt";
  KisenFile kisenFile("../../nodist/data/kisen/01.kif");
  size_t maxGames = 0;
  size_t skipFirstNMatches = 0;
  while ((c = getopt(argc, argv, "N:m:M:q:S:t:w:vh")) != EOF)
  {
    switch(c)
    {
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'm':   progressMin = atoi(optarg);
      break;
    case 'M':   progressMax = atoi(optarg);
      break;
    case 'q':   annotationFileName = optarg;
      break;
    case 'w':   input_filename = optarg;
      break;
    case 'S':   skipFirstNMatches = atoi(optarg);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! input_filename))
    usage(program_name);

  if (! maxGames)
    maxGames = kisenFile.size();
  else
    maxGames += skipFirstNMatches;

  std::ifstream annotationIn(annotationFileName 
			     ? annotationFileName
			     : "/dev/null");
  CaptureAnnotations annotations;
  piecePairEvalTable.loadFromBinaryFile(input_filename);
  boost::scoped_ptr<RecordTest> tester;
  if (true)
    tester.reset(new OrderTest());
  else
    tester.reset(new ParentTest());
  
  for (size_t i=0;i<maxGames;i++)
  {
    annotations.loadFrom(annotationIn);
    if (annotationFileName && (! annotationIn))
      std::cerr << "cannot read " << annotationFileName << "\n";

    if (i < skipFirstNMatches)
      continue;
    if (i % 1000 == 0)
      std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
    if ((i % 100) == 0) 
      std::cerr << '.';
    
    const std::vector<Move> moves=kisenFile.getMoves(i);

    tester->processRecord(moves, annotations);
  }

  return 0;
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
