#define USE_COMPOSIT_EVAL
#define CHECKMATE_DEFAULT_TOTAL_NODE_LIMIT 3000000

#include "osl/game_playing/gameState.h"
#include "osl/game_playing/gnuShogiClient.h"
#include "osl/game_playing/csaClient.h"
#include "osl/game_playing/computerPlayer.h"
#include "osl/game_playing/csaLogger.h"
#include "osl/game_playing/winCountTracer.h"
#include "osl/record/openingBook.h"

#ifdef USE_COMPOSIT_EVAL
#  include "osl/compositEvalHashEffectState.h"
#endif

#include <boost/static_assert.hpp>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::record::opening;
using namespace osl::game_playing;

/**
   Global Params
 */
int limit = 2000;
bool usedatabase = true;
std::string csa_output;

bool issente = false;
int searchNodeLimit = 1000000;

const char* tf_string[] = { "false", "true" };

#if 0
// カテゴリ
#ifndef USE_COMPOSIT_EVAL
typedef MTDF<EvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> mtdf_t;
	     SimpleHashTable,CountRecorder,RealizationProbability> Count;
typedef Count mtdf_t;
#else /* USE_COMPOSIT_EVAL */
// カテゴリ + CompositEval
typedef MTDF<CompositEvalHashEffectState,StandardMoveGenerator,
	     SimpleHashTable,CountRecorder,RealizationProbability> MtdfPairCount;
typedef MtdfPairCount mtdf_t;
#endif /* USE_COMPOSIT_EVAL */
#endif

struct NormalEndOfGame
{
};

#ifdef USE_COMPOSIT_EVAL
std::string pairTableFilename = OSL_DATADIR "sibling-attack.pair";
  typedef CompositEvalHashEffectState state_t;
#else
  typedef EvalHashEffectState state_t;
#endif


void play(int argc,char **argv) 
{
  /** Set output csa file */

  csa_output="gpsshogi.csa";
  CsaTime csaTime(1500);		// TODO
  std::string output_filename = "gpsshogi"+csaTime.getStart()+csa_output;
  std::ofstream output(output_filename.c_str());

  CsaLogger logger(output);
  SimpleState sstate;		// TODO
  logger.init("sente", "gote", sstate);
  
  std::string bookfilename = OSL_DATADIR;
  bookfilename += "joseki.dat";
  WinCountBook book(bookfilename.c_str());

  ComputerPlayerWithBook black(new WinCountTracer(book, false, 100),
			       new MtdfPlayer());
  ComputerPlayerWithBook white(new WinCountTracer(book, false, 100),
			       new MtdfPlayer());

  GameState state;
  GnuShogiClient client(&black, &white, state, logger, std::cin, std::cout);

#ifdef USE_COMPOSIT_EVAL
  Piece_Pair_Eval_Table.loadFromBinaryFile(pairTableFilename.c_str());
#endif
  
  /** Ready */
  while (1)
  {
    client.run();
  }
}


int main(int argc, char **argv)
{
  std::cout << "gpsshogi (compatible with GNU Shogi)\n" << std::flush;

  try
  {
    play(argc, argv);
  }
  catch (NormalEndOfGame&)
  {
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    return 1;
  }
  catch (...)
  {
    std::cerr << "unknown exception \n";
    return 1;
  }
  return 0;
}


// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
