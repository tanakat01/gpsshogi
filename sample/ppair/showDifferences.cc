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
       << " [-m min] [-M max] [-l]\n"
       << "-l loop endlessly\n"
       << endl;
  exit(1);
}

using namespace osl;
using namespace osl::ppair;

int progressMin = 0;
int progressMax = 10000;

int infinite_loop = false;

typedef EvalState<NumEffectState,PieceEval> state_t;

struct Activity
{
  boost::scoped_array<char> flags;
  Activity()
    : flags(new char[PiecePairEvalTable::maxPairIndex])
  {
    std::fill(&flags[0], &flags[PiecePairEvalTable::maxPairIndex], 0);
  }
  void load(size_t threshold, const char *filename);
};
void Activity::load(size_t threshold, const char *filename)
{
  std::ifstream is(filename);
  Table table;
  table.binaryLoad(is);
  size_t total=0, active=0;
  for (size_t i=0; i<PiecePairEvalTable::maxPieceIndex; ++i)
  {
    for (size_t j=i; j<PiecePairEvalTable::maxPieceIndex; ++j)
    {
      ++total;
      const size_t index = PiecePairEvalTable::canonicalIndexOf(i,j);
      if (table.occurrence(index) > threshold)
      {
	++active;
	flags[index] = 1;
      }
    }
  }
  std::cerr << "active relations " << active << " / " << total 
	    << " / " << PiecePairEvalTable::maxPairIndex << "\n";
}

Activity activity;

inline bool enoughOccurrence(unsigned int index)
{
  return activity.flags[index];
}

/**
 * 出現回数がある程度あるものだけを出力
 */
size_t clean_up(IndexList& target)
{
  IndexList cleaned;
  size_t num = 0;
  while (! target.empty())
  {
    unsigned int i1, i2;
    PiecePairEvalTable::meltIndex(target.front(), i1, i2);
    target.pop_front();
    const unsigned int index = 
      PiecePairEvalTable::canonicalIndexOf(i1, i2);
    if (enoughOccurrence(index))
    {
      ++num;
      cleaned.push_front(index);
    }
  }
  target.swap(cleaned);
  return num;
}

/**
 */
size_t count_and_clean_up(IndexList& added, IndexList& removed)
{
  return clean_up(added) + clean_up(removed);
}

/**
 * sparse_regression 用のデータを出力
 */
inline void showIndex(unsigned int index, int val)
{
  printf(" %d %d", index, val);
}

/**
 * state に m を指した後との局面の差分を取り出力する
 */
void computeDifference(state_t& state, Move m, bool supported)
{
  IndexList added, removed;
  PairDifference::diffWithMove(state, m, added, removed);
  const Player turn = state.getTurn();

  printf("%d %d", (supported ^ (turn == BLACK) ? -1 : 1),
	 count_and_clean_up(added, removed));
  for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
  {
    showIndex(*p, 1);
  }
  for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
  {
    showIndex(*p, -1);
  }
  printf("\n");
  fflush(stdout);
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
  size_t threshold=20;
  while ((c = getopt(argc, argv, "N:m:M:t:T:lvh")) != EOF)
  {
    switch(c)
    {
    case 'l':   infinite_loop = true;
      break;
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'm':   progressMin = atoi(optarg);
      break;
    case 'M':   progressMax = atoi(optarg);
      break;
    case 't':   tableFileName = optarg;
      break;
    case 'T':   threshold = atoi(optarg);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! tableFileName))
    usage(program_name);

  activity.load(threshold, tableFileName);

  KisenFile kisenFile("../../nodist/data/kisen/01.kif");
  if (! maxGames)
    maxGames = kisenFile.size();

  do
  {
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
  } while (infinite_loop);
  
  return 0;
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
