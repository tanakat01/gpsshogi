// weightstat.cc
// 棋譜を眺めて評価関数を評価する
#include "osl/ppair/captureAnnotations.h"
#include "osl/search/quiescenceSearch.h"
#include "osl/move_generator/allMoves.h"
#include "osl/move_action/store.h"
#include "osl/record/kisen.h"
#include "osl/stat/histogram.h"
#include "osl/stat/average.h"
#include "osl/moveVector.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/effectUtil.h"
#include "osl/moveVector.h"
#include "osl/pieceEval.h"
#include "osl/progress.h"
#include <boost/scoped_ptr.hpp>
#include <map>
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games] [-OH] "
       << " [-r min] [-R max] [-S skip-first-n-matches] "
       << " [-w weights.dat] \n"
       << " [-t goodness threshold] \n"
       << " -q annotation-file-name\n"
       << endl;
  exit(1);
}


using namespace osl;
using namespace osl::ppair;

int progressMin = 0;
int progressMax = 10000;
size_t movesMin = 0;
size_t movesMax = 10000;
bool ignoreHotMove = false;
int threshold = 0;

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
    const int prevVal = ev.getRawVal();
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
    if (annotations.isTerminal(i))
      break;
    if (ignoreHotMove && annotations.getAnnotation(i))
      goto next;
    
    if (playerToMul(turn)*(ev.getRawVal() - prevVal) > threshold)
    {
      ++numSuccess;
    }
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
  stat::Average allMoves;
  stat::Average quietMoves;
  stat::Average order;
  stat::Average plus;
  size_t numTested, numTotal;
public:
  OrderTest() : numTested(0), numTotal(0)
  {
  }
  ~OrderTest()
  {
    std::cout << "all    " << allMoves.getAverage() << "\n";
    std::cout << "quiet  " << quietMoves.getAverage() << "\n";
    std::cout << "order  " << order.getAverage() << "\n";
    std::cout << "plus   " << plus.getAverage() << "\n";
    std::cout << "plus   " << plus.numElements() << "\n";
    std::cout << "tested " << numTested << "\n";
    std::cout << "total  " << numTotal << " " << (double)numTested/numTotal 
	      << "\n";
  }
  void processRecord(const std::vector<Move>& moves, 
		     const CaptureAnnotations& annotations);
  /** recorded が何番目に高得点だったかを返す */
  void getOrder(NumEffectState& state, Move recorded, int val);
  bool isQuietMove(NumEffectState& state, Move m, int ref) 
  {
    return evalAfterMove(state, m, ref) == ref;
  }
  
  int evalAfterMove(NumEffectState& state, Move m, int ref)
  {
    typedef QuiescenceSearch<state_t,PieceEval> qsearch_t;
    qsearch_t searcher(state);
    DoUndoMoveLock lock(state, m);
    PieceEval ev(state);
    const int val = (state.getTurn() == BLACK) 
      ? searcher.search<BLACK>(ref-2, ref+2, 0, ev, getTo(m))
      : searcher.search<WHITE>(ref+2, ref-2, 0, ev, getTo(m));

    return val;
  }
};

void OrderTest::getOrder(NumEffectState& state, Move recorded, int val)
{
  const Player turn = state.getTurn();
  MoveVector moves;
  move_action::Store store(moves);
  move_generator::AllMoves<SimpleBoard,move_action::Store>::
    generateMoves(turn, state, store);
  this->allMoves.add(moves.size());

  typedef std::multimap<int,Move,std::greater<int> > sorter_t;
  sorter_t sorted;  
  for (size_t i=0; i<moves.size(); ++i)
  {
    if ((! ignoreHotMove) || isQuietMove(state, moves[i], val))
    {
      const int val 
	= playerToMul(turn)*PiecePairEval::diffWithMove(state, moves[i]);
      sorted.insert(std::make_pair(val,moves[i]));
    }
  }
  this->quietMoves.add(sorted.size());
  
  int order = 0;
  for (sorter_t::const_iterator p=sorted.begin(); p!=sorted.end(); ++p,++order)
  {
    if (p->second == recorded)
    {
      this->order.add(order);
      plus.add((p->first > threshold) ? 1 : 0);
      return;
    }
  }
  std::cerr << "recorded move not found (broken annotation?)\n";
#if 0  
  // std::cerr << moves;
  for (sorter_t::const_iterator p=sorted.begin(); p!=sorted.end(); ++p)
  {
    std::cerr << p->first << "\t" << p->second << "\n";
  }
  std::cerr << "target was " << recorded << "\n";
  std::cerr << val << "\t" << isQuietMove(state, recorded, val) << "\n";
  std::cerr << state << "\n";
  abort();
#endif
}

void OrderTest::processRecord(const std::vector<Move>& moves, 
			      const CaptureAnnotations& annotations)
{
  NumEffectState state((BitSimpleState(HIRATE)));
  Progress progress(state);
  PiecePairEval ev(state);
  int valWithSearch = 0;
  for (size_t i=0; i<moves.size(); ++i)
  {
    const Player turn = state.getTurn();
    // const int prevVal = ev.getVal();
    ApplyMoveOfTurn::doMove(ev, state, moves[i]);
    valWithSearch += annotations.getAnnotation(i);
    
    if (EffectUtil::isKingInCheck(alt(turn), state)
	|| (! state.isValidMove(moves[i]))) 
    {
      std::cerr << "e"; // eState;
      break;
    }
    if (i < movesMin)
      goto next;
    if (i >= movesMax)
      break;
    if (progress.getVal() < progressMin)
      goto next;
    if (progress.getVal() >= progressMax)
      break;
    if (annotations.isTerminal(i))
      break;

    ++numTotal;
    if (annotations.getAnnotation(i))
      goto next;

    ++numTested;
    getOrder(state, moves[i], valWithSearch);
    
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
  const char *annotationFileName = 0;
  bool isOrderTest = false;
  while ((c = getopt(argc, argv, "HN:m:M:Oq:r:R:S:t:w:vh")) != EOF)
  {
    switch(c)
    {
    case 'H':	ignoreHotMove = true;
      break;
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'm':   progressMin = atoi(optarg);
      break;
    case 'M':   progressMax = atoi(optarg);
      break;
    case 'O':   isOrderTest = true;
      break;
    case 'q':   annotationFileName = optarg;
      break;
    case 'r':   movesMin = atoi(optarg);
      break;
    case 'R':   movesMax = atoi(optarg);
      break;
    case 'S':   skipFirstNMatches = atoi(optarg);
      break;
    case 't':   threshold = atoi(optarg);
      break;
    case 'w':   input_filename = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! input_filename) || (! annotationFileName))
    usage(program_name);

  if (! maxGames)
    maxGames = kisenFile.size();
  else
    maxGames += skipFirstNMatches;

  std::ifstream annotationIn(annotationFileName);
  CaptureAnnotations annotations;
  const bool success = piecePairEvalTable.loadFromBinaryFile(input_filename);
  assert(success);
  if (! success)
    abort();
  boost::scoped_ptr<RecordTest> tester;
  if (isOrderTest)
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
