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
#include <iomanip>
#include <fstream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::checkmate;
using record::ICsaRecordStream;

/**
 * @file
 * 棋譜を再生しながら，局面に対して詰将棋を呼ぶ.
 * 行: 棋譜番号 手数 [王手回避] [即詰] [詰めろ]
 * 詰将棋のプロパティ: 種類 木の大きさ proof disproof
 * 種類: 0 詰, 1 不詰, 2 不明, 3 不適
 * 不適は，王手でない時の王手回避や，自分に王手がかかっている時の詰めろ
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
std::ostream *output = 0;
void search(size_t id, const char *filename);
void search(size_t id, const osl::vector<osl::Move>& moves);

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;

  bool verbose = true;
  const char *kisenFilename = 0;
  size_t numRecords = 10;
  const char *outputFilename = 0;
  size_t skipFirst = 0;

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

enum ResultType { PROOF=0, DISPROOF=1, UNKNOWN=2, INVALID=3 };

void output_property(ResultType result, int tree_size, 
		     int proof, int disproof, std::ostream& os) 
{
  os << std::setw(4) << result 
     << " " << std::setw(4) << tree_size 
     << " " << std::setw(4) << proof 
     << " " << std::setw(4) << disproof
     << "  ";
}
void output_invalid(std::ostream& os) 
{
  output_property(INVALID, 0, 0, 0, os);
}

/**
 * disproof が分かったノードで仮に反証木を無視した時の証明数.
 * 受方ノード: 反証木以外の子供の証明数の和
 * 攻方ノード: 全ての指手がdisproof になっているはずなので0
 */
int fake_proof_number_in_disproof_tree(const CheckHashRecord *record, const PathEncoding& path)
{
  assert(record);
  const ProofDisProof& pdp = record->proofDisProof;
  assert(isCheckmateFail(pdp) || record->findLoop(path));

  int sum = 0;
  for (CheckMoveList::const_iterator p=record->moves.begin(); 
       p!= record->moves.end(); ++p)
  {
    if (! p->record)
      continue;
    const ProofDisProof& child_pdp = p->record->proofDisProof;
    if (isCheckmateFail(child_pdp))
      sum += getProof(child_pdp);
  }
  return sum;
}
/**
 * proof が分かったノードで仮に証明木を無視した時の反証数.
 * 攻方ノード: 証明木以外の子供の反証数の和
 * 受方ノード: 全ての指手がproof になっているはずなので0
 */
int fake_disproof_number_in_proof_tree(const CheckHashRecord *record)
{
  assert(record);
  const ProofDisProof& pdp = record->proofDisProof;
  assert(isCheckmateSuccess(pdp));

  int sum = 0;
  for (CheckMoveList::const_iterator p=record->moves.begin(); 
       p!= record->moves.end(); ++p)
  {
    if (! p->record)
      continue;
    const ProofDisProof& child_pdp = p->record->proofDisProof;
    if (isCheckmateSuccess(child_pdp))
      sum += getDisProof(child_pdp);
  }
  return sum;
}


void analyze(bool is_checkmate, const CheckHashRecord *record,
	     bool attack_turn, const PathEncoding& path,
	     std::ostream& os)
{
  CheckTableAnalyzer analyzer;
  if (is_checkmate)
  {
    size_t leaf_size;
    const size_t tree_size = 
      analyzer.proofTreeSize(record,path,attack_turn, &leaf_size);
    const size_t fake_disproof
      = fake_disproof_number_in_proof_tree(record) + leaf_size;
    output_property(PROOF, tree_size, leaf_size, fake_disproof, os);
  }
  else
  {
    if (isCheckmateFail(record->proofDisProof) || record->findLoop(path))
    {
      size_t leaf_size;
      const size_t tree_size =	
	analyzer.disproofTreeSize(record,path,!attack_turn,false,&leaf_size);
      const size_t fake_proof
	= fake_proof_number_in_disproof_tree(record, path) + leaf_size;
      output_property(DISPROOF, tree_size, 
		      fake_proof, leaf_size, os);
    }
    else
    {
      const size_t tree_size = analyzer.treeSize(record);
      output_property(UNKNOWN, tree_size, 
		      getProof(record->proofDisProof), 
		      getDisProof(record->proofDisProof), os);
    }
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
  os << recordid << " " << moveid << " ";
  if (! state.hasEffectBy(alt(turn), state.getKingPosition(turn)))
  {
    output_invalid(os);
  }
  else
  {
    // 相手から王手がかかっている
    const bool lose = searcher.isLosingStateSlow(limit, state, path, lastMove);
    const table_t& table = searcher.getTable(alt(turn));
    const CheckHashRecord *record = table.find(state.getHash());
    analyze(lose, record, false, path, os);
  }

  // 相手をつめる
  Move checkMateMove;
  const bool win = searcher.isWinningStateSlow(limit, state, path, checkMateMove);
  const table_t& table = searcher.getTable(turn);
  const CheckHashRecord *record = table.find(state.getHash());

  analyze(win, record, true, path, os);

  // 自分がつめろか?
  if (state.hasEffectBy(alt(turn), state.getKingPosition(turn)))
  {
    output_invalid(os);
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

    analyze(tsumero, tsumeroRecord, true, tsumeroPath, os);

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
