#include "osl/checkmate/dualCheckMateSearcher.h"
#include "osl/checkmate/dualCheckMateSearcher.tcc"
#include "osl/checkmate/checkmateSearcher.tcc"

#include "osl/checkmate/analyzer/checkTableAnalyzer.h"
#include "osl/checkmate/simpleCheckHashTable.h"
#include "osl/checkmate/dominanceTable.h"
#include "osl/checkmate/checkHashRecord.h"
#include "osl/checkmate/checkMateRecorder.h"
#include "osl/checkmate/libertyEstimator.h"
#include "osl/checkmate/pieceCost.h"
#include "osl/checkmate/nullCost.h"
#include "osl/checkmate/nullEstimator.h"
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
 * csa-filenames を再生しながら，局面に対して詰将棋を呼ぶ.
 * 棋譜番号 手数: defense-proof, defense-disproof, attack-proof, attack-disproof, tumero-proof, tsumero-disproof
 * 証明(反証)されたら disproof(proof) は 0.
 * 王手でなければ defense proof/disproof は 0.
 * 自分に王手がかかっていればつめろは読まない.
 * 解けなければ -1 -1.
 */
void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-o out] [-l nodelimit] [-k kisenFileName] "
       << "[-f skip-first-n-records] csa-filenames "
       << endl;
  exit(1);
}

size_t limit = 400000;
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
    case 'l':	limit = atoi(optarg);
      assert(limit);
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

void evalState(std::ostream& os, size_t recordid, size_t moveid, 
	       const SimpleState& sstate, Move lastMove)
{
  HashEffectState state(sstate);
  // typedef DualCheckMateSearcher<HashEffectState,DominanceTable,PureLibertyEstimator,NullCost>
  typedef DualCheckMateSearcher<HashEffectState,DominanceTable,NullEstimator,NullCost>
    searcher_t;
  searcher_t searcher(20000000, false);

  typedef searcher_t::table_t table_t;
  const Player turn = state.getTurn();
  const PathEncoding path(state.getTurn());
  os << recordid << " " << moveid << " \t ";
  if (! state.hasEffectBy(alt(turn), state.getKingPosition(turn)))
  {
    os << "0\t0\t";
  }
  else
  {
    // 相手から王手がかかっている
    const bool lose = searcher.isLosingStateSlow(limit, state, path, lastMove);
    const table_t& table = searcher.getTable(alt(turn));
    const CheckHashRecord *record = table.find(state.getHash());

    CheckTableAnalyzer analyzer;
    if (lose)
    {
      size_t leaf_size;
      const size_t treeSize = analyzer.proofTreeSize(record,path,false, &leaf_size);
      os << treeSize << "\t0\t";
    }
    else
    {
      if (isCheckmateFail(record->proofDisProof) || record->findLoop(path))
      {
	size_t leaf_size;
	const size_t treeSize =	analyzer.disproofTreeSize(record,path,true,false,&leaf_size);
	os << "0\t" << treeSize << "\t";
      }
      else
      {
	os << "-1\t-1\t";
      }
    }
  }

  // 相手をつめる
  Move checkMateMove;
  const bool win = searcher.isWinningStateSlow(limit, state, path, checkMateMove);
  const table_t& table = searcher.getTable(turn);
  const CheckHashRecord *record = table.find(state.getHash());
  CheckTableAnalyzer analyzer;

  if (win)
  {
    size_t leaf_size;
    const size_t treeSize = analyzer.proofTreeSize(record,path,true,&leaf_size);
    os << treeSize << "\t0\t";
  }
  else
  {
    if (isFinal(record->proofDisProof) || record->findLoop(path))
    {
      size_t leaf_size;
      const size_t treeSize = analyzer.disproofTreeSize(record,path,false,false,&leaf_size);
      os << "0\t" << treeSize << "\t";
    }
    else
    {
      os << "-1\t-1\t";
    }
  }

  // 自分がつめろか?
  if (state.hasEffectBy(alt(turn), state.getKingPosition(turn)))
  {
    os << "0\t0\t";
  }
  else
  {
    state.changeTurn();
    const PathEncoding tsumeroPath(state.getTurn());
  
    const bool tsumero 
      = searcher.isWinningStateSlow(limit, state, tsumeroPath, checkMateMove);
    const table_t& tumeroTable = searcher.getTable(alt(turn));
    const CheckHashRecord *tsumeroRecord = tumeroTable.find(state.getHash());
    assert(tsumeroRecord);
    CheckTableAnalyzer analyzer;

    if (tsumero)
    {
      size_t leaf_size;
      const size_t treeSize = analyzer.proofTreeSize(tsumeroRecord,tsumeroPath,true, &leaf_size);
      os << treeSize << "\t0\t";
    }
    else
    {
      if (isFinal(tsumeroRecord->proofDisProof) || tsumeroRecord->findLoop(tsumeroPath))
      {
	size_t leaf_size;
	const size_t treeSize = analyzer.disproofTreeSize(tsumeroRecord,tsumeroPath,false,false,&leaf_size);
	os << "0\t" << treeSize << "\t";
      }
      else
      {
	os << "-1\t-1\t";
      }
    }
    state.changeTurn();
  }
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
      evalState(*output, id, i, state, moves[i-1]);
    }
  }
  catch (...)
  {
    std::cerr << id << " " << i << "\n" << state << "\n";
    throw;
  }
  *output << std::flush;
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
