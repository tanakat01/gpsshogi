#include "osl/checkmate/dualCheckMateSearcher.h"

#include "osl/checkmate/checkTableAnalyzer.h"
#include "osl/checkmate/simpleCheckHashTable.h"
#include "osl/checkmate/dominanceTable.h"
#include "osl/checkmate/checkHashRecord.h"
#include "osl/checkmate/checkMateRecorder.h"
#include "osl/checkmate/libertyEstimator.h"
#include "osl/checkmate/nullEstimator.h"
#include "osl/checkmate/pieceCost.h"
#include "osl/checkmate/nullCost.h"
#include "osl/record/csaString.h"
#include "osl/record/csa.h"
#include "osl/record/record.h"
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
  cerr << "Usage: " << prog << " [-l nodelimit] csa-filenames "
       << endl;
  // csa-filenames を再生しながら，局面に対して詰将棋を呼ぶ
  // 手数: defense-proof, defense-proof, attack-proof, attack-disproof
  // 証明(反証)されたら disproof(proof) は 0
  // 王手でなければ defense proof/disproof は 0
  // 解けなければ -1 -1
  exit(1);
}

size_t limit = 400000;

bool verbose = true;
void search(const char *filename);

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;

  char c;
  while ((c = getopt(argc, argv, "l:vh")) != EOF)
  {
    switch(c)
    {
    case 'l':	limit = atoi(optarg);
      assert(limit);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (argc < 1))
    usage(program_name);

  try
  {
    for (int i=0; i<argc; ++i)
    {
      if (verbose)
	std::cerr << "\nsolving " << argv[i] << "\n";
      search(argv[i]);
    }
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    return 1;
  }
}

void evalState(std::ostream& os, size_t moveid, 
	       HashEffectState& state, Move lastMove)
{
  typedef DualCheckMateSearcher<HashEffectState,DominanceTable,NullEstimator,NullCost>
    searcher_t;
  searcher_t searcher(20000000, false);

  typedef searcher_t::table_t table_t;
  const Player turn = state.getTurn();
  const PathEncoding path(state.getTurn());
  os << moveid << " ";
  if (! state.hasEffectBy(alt(turn), state.getKingPosition(turn)))
  {
    os << "0 0 ";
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
      const size_t treeSize = analyzer.proofTreeSize(record,path,false);
      os << treeSize << " 0 ";
    }
    else
    {
      if (isCheckmateFail(record->proofDisProof)
	  || record->isLoopDetection(path))
      {
	const size_t treeSize =	analyzer.proofTreeSize(record,path,true);
	os << "0 " << treeSize << " ";
      }
      else
      {
	os << "-1 -1 ";
      }
    }
  }

  Move checkMateMove;
  const bool win = searcher.isWinningStateSlow(limit, state, path, checkMateMove);
  const table_t& table = searcher.getTable(turn);
  const CheckHashRecord *record = table.find(state.getHash());
  CheckTableAnalyzer analyzer;

  if (win)
  {
    const size_t treeSize = analyzer.proofTreeSize(record,path,true);
    os << treeSize << " 0 ";
  }
  else
  {
    if (isFinal(record->proofDisProof) || record->isLoopDetection(path))
    {
      const size_t treeSize = analyzer.proofTreeSize(record,path,false);
      os << "0 " << treeSize << " ";
    }
    else
    {
      os << "-1 -1 ";
    }
  }
  os << "\n";
}

void search(const char *filename)
{
  Record rec=CsaFile(filename).getRecord();
  std::vector<osl::Move> moves=rec.getMoves();
  SimpleState sstate=rec.getInitialState();
  HashEffectState state(sstate);

  for (size_t i=0; i<moves.size(); i++)
  {
    ApplyMoveOfTurn::doMove(state, moves[i]);
    if (i < 20)
      continue;
    evalState(std::cout, i, state, moves[i-1]);
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
