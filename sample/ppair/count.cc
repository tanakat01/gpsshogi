/**
 * count
 *
 * piece pair のエントリが何回出現したかを数える
 * あまり出現しないものは重みの計算から除く
 */

#include "osl/kisen.h"
#include "osl/numEffectState.h"
#include "osl/effectUtil.h"
#include "osl/piecePairEval.h"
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
  cerr << "Usage: " << prog << " [-N#games] -o output-filename"
       << " [-m min] [-M max] \n"
       << endl;
  exit(1);
}

using namespace osl;

int progressMin = 0;
int progressMax = 10000;

typedef NumEffectState state_t;

class Activity
{
  boost::scoped_array<int> counts;
public:
  Activity() : counts(new int[PiecePairEvalTable::maxPairIndex])
  {
    std::fill(&counts[0], &counts[PiecePairEvalTable::maxPairIndex], 0);
  }
  void add(int i1, int i2)
  {
    counts[PiecePairEvalTable::indexOf(i1,i2)]++;
    counts[PiecePairEvalTable::indexOf(i2,i1)]++;
  }
  void show(const char *filename);
  void stat();
};

void Activity::show(const char *filename)
{
  FILE *fp = fopen(filename, "w");
  for (unsigned int i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
  {
    fprintf(fp, "%d\n", counts[i]);
  }
  fclose(fp);
}

void Activity::stat()
{
  // for each relation に後でまとめる
  for (int x1=1; x1<=9; ++x1)
  {
    for (int y1=1; y1<=9; ++y1)
    {
      // offboard はあとで
      const Position pos1 = newPosition(x1,y1);
      for (int x2=1; x2<=9; ++x2)
      {
	for (int y2=1; y2<=9; ++y2)
	{
	  const Position pos2 = newPosition(x1,y1);
	  for (int p1=PPAWN; p1<=ROOK; ++p1)
	  {
	    for (int p2=PPAWN; p2<=ROOK; ++p2)
	    {
	      ptype
	    }
	  }
	}
      }
    }
  }
}

Activity activities;

void processState(state_t& state, Move nextMove)
{
  for(int i=0;i<PIECE_SIZE;i++)
  {
    const int index1 = PiecePairEvalTable::getIndexOfPieceNum(state, i);
    for(int j=i;j<PIECE_SIZE;j++)
    {
      const int index2 = PiecePairEvalTable::getIndexOfPieceNum(state, j);
      activities.add(index1, index2);
    }
  }
}

void processRecord(state_t& state, const std::vector<Move>& moves)
{
  for(size_t j=0;j<moves.size();j++)
  {
    const Player turn = state.getTurn();
    const int progress = Progress::getProgress(state);

    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (EffectUtil::isKingInCheck(alt(turn), state)
	|| (! state.isValidMove(moves[j]))) 
    {
      std::cerr << "e"; // eState;
      break;
    }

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
  const char *countFileName = 0;
  while ((c = getopt(argc, argv, "N:m:M:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'm':   progressMin = atoi(optarg);
      break;
    case 'M':   progressMax = atoi(optarg);
      break;
    case 'o':   countFileName = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! countFileName))
    usage(program_name);

  KisenFile kisenFile("../../nodist/data/kisen/01.kif");
  if (! maxGames)
    maxGames = kisenFile.size();

  for (size_t i=0;i<maxGames;i++)
  {
    if(i==172518) 
      continue;
    if (i % 1000 == 0)
      std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
    if ((i % 100) == 0) 
      std::cerr << '.';
    NumEffectState state(kisenFile.getInitialState());
    const std::vector<Move> moves=kisenFile.getMoves(i);
    processRecord(state, moves);
  }

  activities.show(countFileName);
  return 0;
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
