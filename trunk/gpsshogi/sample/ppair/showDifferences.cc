#include "osl/kisen.h"
#include "osl/ppair/probability.h"
#include "osl/ppair/table.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/pairDifference.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/generateAllMoves.h"
#include "osl/moveVector.h"
#include "osl/storeMoveAction.h"
#include "osl/eval.h"
#include "osl/eval.tcc"
#include "osl/pieceEval.h"
#include "osl/pieceEval.tcc"
#include "osl/progress.h"
#include <boost/scoped_array.hpp>
#include <boost/scoped_ptr.hpp>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

// todo: count

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games] -t table_file_name"
       << "[-p min] [-P max]\n"
       << endl;
  exit(1);
}

using namespace osl;
using namespace osl::ppair;

int progressMin = 0;
int progressMax = 10000;

typedef EvalState<NumEffectState,PieceEval> state_t;

Table table;

/**
 * 出現回数がある程度あるものだけを出力
 */
inline bool enoughOccurrence(unsigned int index)
{
  return table.occurrence(index) >= 20;
}

/**
 * sparse_regression 用のデータを出力
 */
inline void showIndex(unsigned int orgIndex, int val)
{
  unsigned int i1, i2;
  PiecePairEvalTable::meltIndex(orgIndex, i1, i2);
  const unsigned int index = 
    PiecePairEvalTable::canonicalIndexOf(i1, i2);
  if (enoughOccurrence(index))
  {
    printf("%d %d ", index, val);
  }
}

/**
 * state に m を指した後との局面の差分を取り出力する
 */
void computeDifference(state_t& state, Move m, bool supported)
{
  IndexList added, removed;
  PairDifference::diffWithMove(state, m, added, removed);
  const Player turn = state.getTurn();

  for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
  {
    showIndex(*p, (turn == BLACK) ?  1 : -1);
  }
  for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
  {
    showIndex(*p, (turn == BLACK) ? -1 :  1);
  }
  printf("\n");
}

// 駒の損得がある手かどうかの判定
// 0 なし
// + 得
// - 損
int valueOfMove(state_t& state, Move nextMove)
{
  return state.computeDiffAfterMoveForRP(state.getTurn(), nextMove);
}

const int hotMoveThreshold = -PtypeEvalTraits<PAWN>::val*2;	// 歩の丸損

void computeComparableSiblings(state_t& state, 
			       Move bestMove, int valueOfBestMove,
			       MoveVector& comparableSiblings)
{
  MoveVector siblings;
  StoreMoveAction store(siblings);
  GenerateAllMoves<BitSimpleState,StoreMoveAction>::
    generateMoves(state.getTurn(), state, store);
  for (size_t k=0; k<siblings.size(); ++k)
  {
    const Move m = siblings[k];
    if (m == bestMove)
      continue;

    // 実際には指さなかった手
    const int value = valueOfMove(state, m);
    if (value >= valueOfBestMove)
      comparableSiblings.add(m);
  }
}

void processState(state_t& state, Move nextMove)
{
  const int valueOfNextMove = valueOfMove(state, nextMove);
  if (valueOfNextMove <= hotMoveThreshold)
    return;
  
  MoveVector comparableSiblings;
  computeComparableSiblings(state, nextMove, valueOfNextMove, comparableSiblings);
  
  if (comparableSiblings.size() == 0)
    return;
  
  computeDifference(state, nextMove, true);
  for (size_t k=0; k<comparableSiblings.size(); ++k)
  {
    const Move m = comparableSiblings[k];
    computeDifference(state, m, false);
  }
}

void processRecord(state_t& state, const std::vector<Move>& moves)
{
  for(size_t j=0;j<moves.size();j++){
    const Player turn = state.getTurn();
    const int myKingIndex=ptypeTable.getKingIndex(turn);
    const int opKingIndex=ptypeTable.getKingIndex(alt(turn));
    const Position myKingPosition=getPosition(state.getPieceOf(myKingIndex));
    const Position opKingPosition=getPosition(state.getPieceOf(opKingIndex));
    const int progress = Progress::getProgress(state);

    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (state.hasEffectBy(turn,opKingPosition) 
	|| (! state.isAlmostValidMove(moves[j]))) {
      std::cerr << "e"; // eState;
      break;
    }
    // 王手から逃げることしかできないので統計からは外す
    if (state.hasEffectBy(alt(turn),myKingPosition))
      goto next;

    if (progress < progressMin)
      goto next;
    if (progress >= progressMax)
      break;

    processState(state, moves[j]);
  next:
    state.doMove(moves[j]);
  }
}

void dumpTo(Table& table, const char *filename)
{
  std::cerr << "\nwriting to " << filename << "\n";
  const std::pair<double,double> minMax = table.makeSymmetric();
  std::cerr << "min, max " << minMax.first << " " << minMax.second << "\n";

  std::ofstream os(filename);
  table.binaryDump(os);
}

int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  size_t maxGames = 0;
  const char *tableFileName = 0;
  while ((c = getopt(argc, argv, "N:m:M:t:vh")) != EOF)
  {
    switch(c)
    {
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'm':   progressMin = atoi(optarg);
      break;
    case 'M':   progressMax = atoi(optarg);
      break;
    case 't':   tableFileName = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! tableFileName))
    usage(program_name);

  std::ifstream is(tableFileName);
  table.binaryLoad(is);

  KisenFile kisenFile("../../nodist/data/kisen/01.kif");
  if (! maxGames)
    maxGames = kisenFile.size();
  
  for (size_t i=0;i<maxGames;i++)
  {
    if(i==172518) continue;
    if (i % 1000 == 0)
      std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
    if ((i % 100) == 0) 
      std::cerr << '.';
    NumEffectState nState(kisenFile.getInitialState());
    state_t eState(nState);
    const std::vector<Move> moves=kisenFile.getMoves(i);
    processRecord(eState, moves);
  }

  return 0;
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
