#include "osl/kisen.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/pairDifference.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/generateAllMoves.h"
#include "osl/generateEscapeMoves.h"
#include "osl/effectUtil.h"
#include "osl/moveVector.h"
#include "osl/storeMoveAction.h"
#include "osl/eval.h"
#include "osl/eval.tcc"
#include "osl/pieceEval.h"
#include "osl/progress.h"
#include <boost/scoped_array.hpp>
#include <boost/scoped_ptr.hpp>
#include <bitset>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

// todo: count

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N#games] -a occurrence-filename"
       << " [-m min] [-M max] [-l] [-T threshold=20] \n"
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

typedef std::bitset<PiecePairEvalTable::maxPairIndex> activity_t;
activity_t activities;

void load(const char *filename, int threshold)
{
  FILE *fp = fopen(filename, "r");
  for (size_t i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
  {
    int occur;
    fscanf(fp, "%d", &occur);
    if (occur > threshold)
      activities.set(i);
  }
  fclose(fp);
}

inline bool enoughOccurrence(unsigned int index)
{
  return activities[index];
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
  return PieceEval::computeDiffAfterMoveForRP(state, nextMove);
}

void generateSiblings(const state_t& state, 
		      MoveVector& siblings)
{
  StoreMoveAction store(siblings);
  if (EffectUtil::isKingInCheck(state.getTurn(), state))
  {
    if (player == BLACK)
      GenerateEscapeMoves<BLACK,NumEffectState,StoreMoveAction>::
	generateMoves(state, state.getKingPiece<BLACK>(), store);
    else
      GenerateEscapeMoves<WHILE,NumEffectState,StoreMoveAction>::
	generateMoves(state, state.getKingPiece<WHILE>(), store);
  }
  else
  {
    GenerateAllMoves<SimpleBoard,StoreMoveAction>::
      generateMoves(state.getTurn(), state, store);
  }
}

void processState(state_t& state, Move nextMove)
{
  MoveVector siblings;
  generateSiblings(state, siblings);
  if (siblings.size() == 1) // only nextMove
    return;

  computeDifference(state, nextMove, true);
  for (size_t k=0; k<siblings.size(); ++k)
  {
    const Move m = siblings[k];
    if (m == nextMove)
      continue;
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
  const char *activityFileName = 0;
  size_t threshold=20;
  while ((c = getopt(argc, argv, "N:m:M:t:a:lvh")) != EOF)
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
    case 'a':   activityFileName = optarg;
      break;
    case 'T':   threshold = atoi(optarg);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! activityFileName))
    usage(program_name);

  load(activityFileName, threshold);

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
