#include "osl/kisen.h"
#include "osl/ppair/indexList.h"
#include "osl/ppair/pairDifference.h"
#include "osl/ppair/activity.h"
#include "osl/numEffectState.h"
#include "osl/piecePairEval.h"
#include "osl/generateAllMoves.h"
#include "osl/generateEscapeMoves.h"
#include "osl/effectUtil.h"
#include "osl/moveVector.h"
#include "osl/storeMoveAction.h"
#include "osl/eval.h"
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

typedef NumEffectState state_t;
Activity activities;

size_t count_and_clean_up(IndexList& added, IndexList& removed)
{
  return activities.cleanUp(added) + activities.cleanUp(removed);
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
void computeDifference(const state_t& state, int progress, Move m, 
		       bool supported)
{
  IndexList added, removed;
  PairDifference::diffWithMove(state, m, added, removed);
  const Player turn = state.getTurn();

  printf("%d %d", (supported ^ (turn == BLACK) ? -1 : 1),
	 count_and_clean_up(added, removed)+1);
  for (IndexList::const_iterator p=added.begin(); p!=added.end(); ++p)
  {
    showIndex(*p, progress);
  }
  for (IndexList::const_iterator p=removed.begin(); p!=removed.end(); ++p)
  {
    showIndex(*p, -progress);
  }

  const int pieceVal 
    = PieceEval::computeDiffAfterMove(state.getTurn(), state, m);
  // FIXME: 0番目が PiecePairEvalTable で使われないことに依存
  showIndex(0, pieceVal);	

  printf("\n");
  // fflush(stdout);
}

void generateSiblings(const state_t& state, 
		      MoveVector& siblings)
{
  const Player turn = state.getTurn();
  StoreMoveAction store(siblings);
  if (EffectUtil::isKingInCheck(turn, state))
  {
    if (turn == BLACK)
      GenerateEscapeMoves<BLACK,NumEffectState,StoreMoveAction>::
	generateMoves(state, state.getKingPiece<BLACK>(), store);
    else
      GenerateEscapeMoves<WHITE,NumEffectState,StoreMoveAction>::
	generateMoves(state, state.getKingPiece<WHITE>(), store);
  }
  else
  {
    GenerateAllMoves<SimpleBoard,StoreMoveAction>::
      generateMoves(state.getTurn(), state, store);
  }
}

void processState(const state_t& state, int progress, Move nextMove)
{
  MoveVector siblings;
  generateSiblings(state, siblings);
  if (siblings.size() == 1) // only nextMove
    return;

  computeDifference(state, progress, nextMove, true);
  for (size_t k=0; k<siblings.size(); ++k)
  {
    const Move m = siblings[k];
    if (m == nextMove)
      continue;
    computeDifference(state, progress, m, false);
  }
}

void processRecord(state_t& state, const std::vector<Move>& moves)
{
  Progress progress(state);
  for(size_t j=0;j<moves.size();j++)
  {
    const Player turn = state.getTurn();

    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (EffectUtil::isKingInCheck(alt(turn), state)
	|| (! state.isValidMove(moves[j]))) 
    {
      std::cerr << "e"; // eState;
      break;
    }

    if (progress.getVal() < progressMin)
      goto next;
    if (progress.getVal() >= progressMax)
      break;

    processState(state, progress.getVal(), moves[j]);
  next:
    ApplyMoveOfTurn::doMove(progress, state, moves[j]);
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

  activities.load(activityFileName, threshold);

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
