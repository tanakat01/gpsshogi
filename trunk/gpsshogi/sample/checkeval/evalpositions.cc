#include "nearKing24.h"
#include "kisen_position.h"
#include "analyze_check_result.h"

#include "osl/checkmate/dualCheckMateSearcher.h"
#include "osl/checkmate/dualCheckMateSearcher.tcc"
#include "osl/checkmate/checkmateSearcher.tcc"
#include "osl/checkmate/dominanceTable.h"
#include "osl/checkmate/nullCost.h"
#include "osl/checkmate/nullEstimator.h"

#include "osl/record/csaString.h"
#include "osl/record/csa.h"
#include "osl/record/record.h"
#include "osl/simpleState.h"
#include "osl/hashEffectState.h"

#include <boost/scoped_ptr.hpp>
#include <sstream>
#include <string>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <cmath>
#include <unistd.h>

using namespace osl;
using namespace osl::checkmate;
using namespace osl::checkeval;
using record::ICsaRecordStream;

struct ValueMapping
{
  enum { STEPS = 20};
  
  CArray<int, STEPS> proofs;
  CArray<int, STEPS> disproofs;
  static int index(const double& val) 
  {
    const int result = static_cast<int>(floor((val+1.0)*10));
    return std::max(0, std::min(STEPS-1, result));
  }
  void mapTo(const double& value, unsigned int& proof, unsigned int& disproof)
  {
    const int index = ValueMapping::index(value);
    proof = proofs[index];
    disproof = disproofs[index];
  }
  void load(const char *filename)
  {
    std::ifstream is(filename);
    assert(is);
    for (int i=0; i<STEPS; ++i)
    {
      is >> proofs[i] >> disproofs[i];
    }
    assert(is);
  }
};

struct NearKing24Estimator
{
  /** 攻撃側の move に対する proofNumber と disProofNumber を予想する */
  static void attackH(Player attacker, SimpleState& state, Move move, 
		      unsigned int& proofNumber, unsigned int& disProofNumber)
  {
    proofNumber = 1;
    disProofNumber = 1;
    // estimate(attacker, state, move, proofNumber, disProofNumber);
  }
      
  /** 防御側の move に対する proofNumber と disProofNumber を予想する */
  static void defenseH(Player attacker, SimpleState& state, Move move, 
		       unsigned int& proofNumber, unsigned int& disProofNumber)
  {
    estimate(attacker, state, move, proofNumber, disProofNumber);
  }
  static CArray<double,NearKing24::MAX_INDEX> weights;
  static ValueMapping mapping;
  static void estimate(Player attacker, SimpleState& state, Move move, 
		       unsigned int& proofNumber, unsigned int& disProofNumber)
  {
    DoUndoMoveLock lock(state, move);
    NearKing24 castle(state, alt(attacker));
    NearKing24::instance_t a = castle.make_instance();
    const double value = NearKing24::dot_product(a, &weights[0]);
    mapping.mapTo(value, proofNumber, disProofNumber);
  }

  static void init(const char *weights_filename, const char *mapping_filename)
  {
    std::ifstream is(weights_filename);
    assert(is);
    for (int i=0; i<NearKing24::MAX_INDEX; ++i)
    {
      is >> weights[i];
    }
    assert(is);
    mapping.load(mapping_filename);
  }
};

CArray<double,NearKing24::MAX_INDEX> NearKing24Estimator::weights;
ValueMapping NearKing24Estimator::mapping;

/**
 * @file
 * 指定された局面の詰具合を表示
 */
void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-o out] [-l nodelimit] [-k kisen_file_name] "
       << " -w weights " << " -m mapping "
       << endl;
  exit(1);
}

std::ostream *output = 0;

bool verbose = true;
void process_position(KisenFile&, int record_id, int move_id);
size_t limit = 400000;

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  const char *kisen_filename = 0;
  const char *output_filename = 0;
  const char *weights = 0, *mapping = 0;

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "k:o:w:m:vh")) != EOF)
  {
    switch(c)
    {
    case 'k':	kisen_filename = optarg;
      break;
    case 'l':	limit = atoi(optarg);
      assert(limit);
      break;
    case 'o':	output_filename = optarg;
      assert(output_filename);
      break;
    case 'm':	mapping = optarg;
      break;
    case 'w':	weights = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (! kisen_filename))
    usage(program_name);

  if (weights && mapping) 
  {
    NearKing24Estimator::init(weights, mapping);
  }

  boost::scoped_ptr<std::ostream> os;
  if (output_filename)
  {
    os.reset(new std::ofstream(output_filename));
    output = &*os;
  }
  else
  {
    output = &std::cout;
  }

  try
  {
    nice(20);
    if (kisen_filename)
    {
      KisenFile kisen_file(kisen_filename);
      std::string line;
      while (std::getline(std::cin, line))
      {
	std::istringstream ss(line);
	int record_id, move_id;
	ss >> record_id >> move_id;
	assert(ss);
	process_position(kisen_file, record_id, move_id);
      }
    }
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    return 1;
  }
}


void process_position(KisenFile& kisen_file, int record_id, int move_id)
{
  const SimpleState sstate = kisen_position(kisen_file, record_id, move_id);

  HashEffectState state(sstate);
  // typedef DualCheckMateSearcher<HashEffectState,DominanceTable,NullEstimator,NullCost>
  typedef DualCheckMateSearcher<HashEffectState,DominanceTable,NearKing24Estimator,NullCost>
    searcher_t;
  searcher_t searcher(20000000, false);

  typedef searcher_t::table_t table_t;
  // const Player turn = state.getTurn();
  // const PathEncoding path(state.getTurn());
  *output << record_id << " " << move_id << " ";

  // 取り合えず詰めろだけ
  // changeTurn は済んでいるはず
  {
    Move checkMateMove;
    const Player tsumero_turn = state.getTurn();
    const PathEncoding tsumeroPath(tsumero_turn);
    const bool tsumero 
      = searcher.isWinningStateSlow(limit, state, tsumeroPath, checkMateMove);
    const table_t& tumeroTable = searcher.getTable(tsumero_turn);
    const CheckHashRecord *tsumeroRecord = tumeroTable.find(state.getHash());
    assert(tsumeroRecord);

    analyze_check_result(tsumero, tsumeroRecord, true, tsumeroPath, *output);
  }
  *output << "\n" << std::flush;


#if 0
  assert((move_id < 0) ^ ((abs(move_id) % 2) == (state.getTurn() == BLACK)));
  const Player attacker = (move_id < 0) ? state.getTurn() : alt(state.getTurn());
  const Player defender = alt(attacker);
  // std::cerr << state.getTurn() << " " << attacker << "\n";
  NearKing24 castle(state, defender);
#endif
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
