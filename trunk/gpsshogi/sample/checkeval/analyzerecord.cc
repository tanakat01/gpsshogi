#include "osl/checkmate/dualCheckMateSearcher.h"

#include "osl/checkmate/checkTableAnalyzer.h"
#include "osl/checkmate/simpleCheckHashTable.h"
#include "osl/checkmate/dominanceTable.h"
#include "osl/checkmate/checkHashRecord.h"
#include "osl/checkmate/checkMateRecorder.h"
#include "osl/checkmate/libertyEstimator.h"
#include "osl/checkmate/pieceCost.h"
#include "osl/checkmate/nullCost.h"
#include "osl/record/csaString.h"
#include "osl/record/csa.h"
#include "osl/record/record.h"
#include "osl/record/kisen.h"
#include "osl/hashEffectState.h"
#include "osl/perfmon.h"

#include <boost/scoped_ptr.hpp>
#include <sstream>
#include <string>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::checkmate;
using record::ICsaRecordStream;
void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-o out] [-k kisenFileName] [-f skip-first-n-records] csa-filenames "
       << endl;
  // csa-filenames ¤òºÆÀ¸¤·¤Ê¤¬¤é¡¤¶ÉÌÌ¤Î´ÑÂ¬ÃÍ¤òÉ½¼¨
  // »ý¶ð Àè¼ê Êâ¹á·Ë¶ä¶â³ÑÈô ¸å¼ê Êâ¹á·Ë¶ä¶â³ÑÈô
  // ¶Ì¤Î°ÌÃÖ, ¼þ¤ê¤Î¶ð PtypeO*8 (Àè¼ê/¸å¼ê)
  exit(1);
}

size_t skipFirst = 0;
std::ostream *output = 0;

bool verbose = true;
void search(size_t id, const char *filename);
void search(size_t id, const std::vector<osl::Move>& moves);

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  const char *kisenFilename = 0;
  size_t numRecords = 10;
  const char *outputFilename = 0;

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "F:N:k:l:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'F':	skipFirst = atoi(optarg);
      break;
    case 'N':	numRecords = atoi(optarg);
      break;
    case 'k':	kisenFilename = optarg;
      break;
    case 'o':	outputFilename = optarg;
      assert(outputFilename);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || ((! kisenFilename) && (argc < 1)))
    usage(program_name);

  boost::scoped_ptr<std::ostream> os;
  if (outputFilename)
  {
    os.reset(new std::ofstream(outputFilename));
    output = &*os;
  }
  else
  {
    output = &std::cout;
  }

  try
  {
    nice(20);
    if (kisenFilename)
    {
      KisenFile kisenFile(kisenFilename);
      if (numRecords == 0)
	numRecords = kisenFile.size();
      for (size_t i=skipFirst; i<numRecords+skipFirst; i++)
      {
	if (i % 1000 == 0)
	  std::cerr << "\nprocessing " << i << "-" << i+1000 << " th record\n";
	const std::vector<Move> moves=kisenFile.getMoves(i);
	search(i, moves);
      }
    }
    for (int i=skipFirst; i<argc; ++i)
    {
      if (verbose)
	std::cerr << "\nsolving " << argv[i] << "\n";
      search(i, argv[i]);
    }
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    return 1;
  }
}

void printStand(std::ostream& os, PieceStand stand)
{
  os << stand.get(PAWN) << " ";
  os << stand.get(LANCE) << " ";
  os << stand.get(KNIGHT) << " ";
  os << stand.get(SILVER) << " ";
  os << stand.get(GOLD) << " ";
  os << stand.get(BISHOP) << " ";
  os << stand.get(ROOK) << " ";
}

/**
 * @param pl ¼éÈ÷Â¦
 */
void printLocation(std::ostream& os, Player pl, const SimpleState& state, 
		   Position pos, Direction dir)
{
  const Position target = pos + directionTable.getOffset(pl, dir);
  if (isOnBoard(target))
  {
    os << (int)getPtypeO(state.getPieceAt(target))
       << " " << state.hasEffectBy(alt(pl), target) << " ";
  }
  else
  {
    os << (int)getPtypeO(PIECE_EDGE) << " " << 0 << " ";
  }
}

void printCastle(std::ostream& os, Player P, const SimpleState& state)
{
  const Position pos = state.getKingPosition(P);
  os << getX(pos) << getY(pos) << "  ";
  printLocation(os, P, state, pos, UL);
  printLocation(os, P, state, pos, U);
  printLocation(os, P, state, pos, UR);
  printLocation(os, P, state, pos, L);
  printLocation(os, P, state, pos, R);
  printLocation(os, P, state, pos, DL);
  printLocation(os, P, state, pos, D);
  printLocation(os, P, state, pos, DR);
}

void analyzeState(std::ostream& os, size_t recordid, size_t moveid, 
		  const SimpleState& state, Move lastMove)
{
  assert((moveid % 2) == (state.getTurn() == BLACK));
  os << recordid << " " << moveid << "\t ";
  PieceStand blackStand, whiteStand;
  for (int num=0; num<PIECE_SIZE; num++)
  {
    if (state.getOffBoardMask(BLACK).isSet(num))
    {
      blackStand.add(numTable.getPtype(num));
    }
    else if (state.getOffBoardMask(WHITE).isSet(num))
    {
      whiteStand.add(numTable.getPtype(num));
    }
  }
  printStand(os, blackStand);
  os << "\t";
  printStand(os, whiteStand);
  os << "\t";
  printCastle(os, BLACK, state);
  os << "\t";
  printCastle(os, WHITE, state);
  os << "\n";
}

void search(size_t id, const std::vector<osl::Move>& moves)
{
  SimpleState state(HIRATE);
  size_t i=0;
  try
  {
    for (; i<moves.size(); i++)
    {
      ApplyMoveOfTurn::doMove(state, moves[i]);
      if (i < 40)
	continue;
      analyzeState(*output, id, i, state, moves[i-1]);
    }
  }
  catch (...)
  {
    std::cerr << id << " " << i << "\n" << state << "\n";
    throw;
  }
}

void search(size_t id, const char *filename)
{
  Record rec=CsaFile(filename).getRecord();
  std::vector<osl::Move> moves=rec.getMoves();
  search(id, moves);
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
