// findQuiescence
#include "osl/quiescenceSearch.h"
#include "osl/kisen.h"
#include "osl/numEffectState.h"
#include "osl/pieceEval.h"
#include <iostream>
#include <cstddef>
#include <unistd.h>
using namespace osl;

void usage(const char *program_name)
{
  std::cerr << program_name << " [-N maxGames]\n";
  exit(1);
}

typedef QuiescenceSearch<NumEffectState,PieceEval> qsearcher_t;
int search(qsearcher_t& qs, Player P, int prevVal,
	   PieceEval ev, Position lastTo)
{
  if (P == BLACK)
  {
    AlphaBetaWindow w(prevVal-1, prevVal+1);
    return qs.search<BLACK>(w, ev, lastTo);
  }
  else
  {
    AlphaBetaWindow w(prevVal+1, prevVal-1);
    return qs.search<WHITE>(w, ev, lastTo);
  }
}

void processRecord(const std::vector<Move>& moves)
{
  NumEffectState state((BitSimpleState(HIRATE)));
  qsearcher_t qs(state);
  PieceEval ev(state);
  for (size_t i=0; i<moves.size(); ++i)
  {
    const Position opKingPosition 
      = state.getKingPosition(alt(state.getTurn()));
    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (state.hasEffectBy(state.getTurn(),opKingPosition))
    {
      std::cerr << "e"; // state;
      break;
    }

    const int prevVal = ev.getVal();

    ApplyMoveOfTurn::doMove(ev, state, moves[i]);
    ApplyMoveOfTurn::doMove(state, moves[i]);

    const int newVal = search(qs, state.getTurn(), prevVal,
			      ev, getTo(moves[i]));
    if (prevVal == newVal)
    {
      // std::cout << "\n" << state;
      std::cout << i << " ";
      // csaShow(std::cout, moves[i]);
      // std::cout << " ";
    }
  }
  std::cout << "\n";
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
  while ((c = getopt(argc, argv, "N:vh")) != EOF)
  {
    switch(c)
    {
    case 'N':   maxGames = atoi(optarg);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag)
    usage(program_name);

  KisenFile kisenFile("../../nodist/data/kisen/01.kif");
  if (! maxGames)
    maxGames = kisenFile.size();

  for (size_t i=0;i<maxGames;i++)
  {
    if (i % 1000 == 0)
      std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
    if ((i % 100) == 0) 
      std::cerr << '.';
    const std::vector<Move>& moves=kisenFile.getMoves(i);
    processRecord(moves);
  }

  return 0;
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
