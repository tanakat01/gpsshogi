#include "osl/checkmate/dualCheckMateSearcher.h"

#include "osl/checkmate/analyzer/checkTableAnalyzer.h"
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

/**
 * @file
 * csa-filenames を再生しながら，局面の観測値を表示
 * 持駒 先手 歩香桂銀金角飛 後手 歩香桂銀金角飛
 * 玉の位置, 周りの駒 PtypeO*8 (先手/後手)
 */
void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-o out] [-k kisenFileName] [-f skip-first-n-records] csa-filenames "
       << endl;
  exit(1);
}

size_t skipFirst = 0;
std::ostream *output = 0;

bool verbose = true;
void search(size_t id, const char *filename);
void search(size_t id, const osl::vector<osl::Move>& moves);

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
	const osl::vector<Move> moves=kisenFile.getMoves(i);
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

// 0..29 にpack
int packPtypeO(PtypeO ptypeo)
{
  const Ptype ptype = getPtype(ptypeo);
  switch (ptype)
  {
  case PTYPE_EMPTY: 
  case PTYPE_EDGE: 
    return ptype;
  default:
    assert(isPiece(ptype));
  }
  if (getOwner(ptypeo) == BLACK)
    return ptype;
  return ptype - PTYPE_PIECE_MIN + PTYPE_MAX + 1;
}


/**
 * @param pl 守備側
 */
void printLocation(std::ostream& os, Player pl, const SimpleState& state, 
		   Position pos, Direction dir)
{
  const Position target = pos + directionTable.getOffset(pl, dir);
  if (isOnBoard(target))
  {
    os << packPtypeO(getPtypeO(state.getPieceAt(target)))
       << " " << state.hasEffectBy(alt(pl), target) << " ";
  }
  else
  {
    os << packPtypeO(getPtypeO(PIECE_EDGE)) << " " << 0 << " ";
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

void search(size_t id, const osl::vector<osl::Move>& moves)
{
  SimpleState state(HIRATE);
  size_t i=0;
  try
  {
    for (; i<moves.size(); i++)
    {
      ApplyMoveOfTurn::doMove(state, moves[i]);
      const Position opKingPosition 
	= state.getKingPosition(alt(state.getTurn()));
      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      if (state.hasEffectBy(state.getTurn(),opKingPosition))
      {
	std::cerr << "e"; // state;
	break;
      }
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
  osl::vector<osl::Move> moves=rec.getMoves();
  search(id, moves);
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
