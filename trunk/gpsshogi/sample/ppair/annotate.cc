// annotate.cc
// 棋譜の指手に，取り合い探索による駒価値の増減を注釈する
#include "osl/search/quiescenceSearch.h"
#include "osl/record/kisen.h"
#include "osl/stat/histogram.h"
#include "osl/numEffectState.h"
#include "osl/pieceEval.h"
#include "osl/carray.h"
#include <iostream>
#include <fstream>
#include <cstddef>
#include <unistd.h>
using namespace osl;

void usage(const char *program_name)
{
  std::cerr << program_name << " [-N maxGames]\n";
  exit(1);
}

/**
 * 1試合のannotation
 */
struct CaptureAnnotations
{
  CArray<signed char, 256> annotations;
  static const int granularity = 50;
  static const int winValue = 127;
  CaptureAnnotations()
  {
    std::fill(annotations.begin(), annotations.end(), (signed char)0);
  }
  void setAnnotation(size_t i, int val)
  {
    annotations[i] = val / granularity;
    assert(annotations[i] < winValue);
    assert(annotations[i] > -winValue);
  }
  void setWin(size_t i)
  {
    annotations[i] = winValue;
  }
  void setLose(size_t i)
  {
    annotations[i] = -winValue;
  }
  
  int getAnnotation(size_t i) const
  {
    return annotations[i] * granularity;
  }  
  void dumpTo(std::ostream& os)
  {
    os.write(reinterpret_cast<const char*>(annotations.begin()), 
	     sizeof(annotations));
  }
  bool loadFrom(std::istream& is)
  {
    is.read(reinterpret_cast<char*>(annotations.begin()), 
	    sizeof(annotations));
    return is;
  }
};

typedef QuiescenceSearch<NumEffectState,PieceEval> qsearcher_t;

stat::Histogram histogram(200, 40, -4000);
size_t numWin = 0, numLose = 0;

void processRecord(const std::vector<Move>& moves, std::ostream& out)
{
  CaptureAnnotations annotations;
  NumEffectState state((BitSimpleState(HIRATE)));
  qsearcher_t qs(state);
  PieceEval ev(state);
  for (size_t i=0; i<std::min(256u, moves.size()); ++i)
  {
    const Player turn = state.getTurn();
    const Position opKingPosition 
      = state.getKingPosition(alt(turn));
    // 自分の手番で相手の王が利きがある => 直前の手が非合法手
    if (state.hasEffectBy(turn, opKingPosition))
    {
      std::cerr << "e"; // state;
      break;
    }

    const int prevVal = ev.getVal();

    ApplyMoveOfTurn::doMove(ev, state, moves[i]);
    ApplyMoveOfTurn::doMove(state, moves[i]);
    const int newVal = qs.search(alt(turn), ev, getTo(moves[i]));
    int diff = newVal - prevVal;
    if (qsearcher_t::isWinValue(turn, newVal))
    {
      annotations.setWin(i);
      ++numWin;
    }
    else if (qsearcher_t::isWinValue(alt(turn), newVal))
    {
      annotations.setLose(i);
      ++numLose;
    }
    else
    {
      annotations.setAnnotation(i, diff);
      histogram.add(diff);
    }
  }
  annotations.dumpTo(out);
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
  const char *outputFilename=0;
  
  while ((c = getopt(argc, argv, "N:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'N':   maxGames = atoi(optarg);
      break;
    case 'o':   outputFilename = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! outputFilename))
    usage(program_name);

  std::ofstream os(outputFilename);
  
  KisenFile kisenFile("../../nodist/data/kisen/01.kif");
  if (! maxGames)
    maxGames = kisenFile.size();
  
  for (size_t i=0;i<maxGames;i++)
  {
    if (i % 1000 == 0)
    {
      if (i % 10000 == 0)
      {
	std::cerr << "\n";
	histogram.show(std::cerr);
	std::cerr << "win " << numWin << " lose " << numLose << "\n";
      }
      std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
    }
    if ((i % 100) == 0) 
      std::cerr << '.';
    const std::vector<Move>& moves=kisenFile.getMoves(i);
    processRecord(moves, os);
  }

  return 0;
}
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
