/**
 * テスト実行
 */
#include "kisen_position.h"
#include "analyze_check_result.h"

#include "osl/checkmate/h_estimator/nearKing24.h"
#include "osl/checkmate/dualCheckMateSearcher.h"
#include "osl/checkmate/dualCheckMateSearcher.tcc"
#include "osl/checkmate/checkmateSearcher.tcc"
#include "osl/checkmate/dominanceTable.h"
#include "osl/checkmate/nullCost.h"
#include "osl/checkmate/nullEstimator.h"

#include "osl/record/csaRecord.h"
#include "osl/hashEffectState.h"
#include "osl/effectUtil.h"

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
using namespace osl::checkmate::h_estimator;
using record::csa::ICsaRecordStream;

#if 0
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
  /** 攻撃側の move に対する proof_number と disproof_number を予想する */
  static void attackH(Player attacker, SimpleState& state, Move move, 
		      unsigned int& proof_number, unsigned int& disproof_number)
  {
    proof_number = 1;
    disproof_number = 1;
    // estimate(attacker, state, move, proof_number, disproof_number);
  }
      
  /** 防御側の move に対する proof_number と disproof_number を予想する */
  static void defenseH(Player attacker, SimpleState& state, Move move, 
		       unsigned int& proof_number, unsigned int& disproof_number)
  {
    estimate(attacker, state, move, proof_number, disproof_number);
  }
  static CArray<double,NearKing24::MAX_INDEX> weights;
  static void estimate(Player attacker, SimpleState& state, Move move, 
		       unsigned int& proof_number, unsigned int& disproof_number)
  {
    DoUndoMoveLock lock(state, move);
    NearKing24 castle(state, alt(attacker));
    NearKing24::instance_t a = castle.make_instance();
    const double value = NearKing24::dot_product(a, &weights[0]);
    mapping.mapTo(value, proof_number, disproof_number);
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
#endif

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
bool null_mode = false;

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  const char *kisen_filename = 0;
  const char *output_filename = 0;
  const char *proof = 0, *disproof = 0;

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "k:o:p:d:vh")) != EOF)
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
    case 'p':	proof = optarg;
      break;
    case 'd':	disproof = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (! kisen_filename))
    usage(program_name);

  if (proof && disproof)
  {
    NearKing24Estimator2::init(proof, disproof);
    null_mode = false;
  }
  else
  {
    null_mode = true;
    std::cerr << "null eval mode\n";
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
  typedef DualCheckMateSearcher<HashEffectState,DominanceTable,NullEstimator,NullCost> null_searcher_t;
  typedef DualCheckMateSearcher<HashEffectState,DominanceTable,NearKing24Estimator2,NullCost>
    searcher_t;
  null_searcher_t null_searcher(20000000, false);
  searcher_t searcher(20000000, false);

  typedef searcher_t::table_t table_t;
  // const Player turn = state.getTurn();
  // const PathEncoding path(state.getTurn());
  *output << record_id << " " << move_id << " ";

  // escape か sokudumi かは本当は判別がつかない
  const Player turn = state.getTurn();
  const bool is_escape = EffectUtil::isKingInCheck(turn, state);

  const PathEncoding path(turn);
  bool checkmate;
  if (is_escape)
  {
    if (null_mode) 
      checkmate = null_searcher.isLosingStateSlow(limit, state, path);
    else
      checkmate = searcher.isLosingStateSlow(limit, state, path);
  }
  else
  {
    // 詰めろの場合のchangeTurn は済んでいるはず
    Move checkmate_move;
    if (null_mode) 
      checkmate = null_searcher.isWinningStateSlow(limit, state, path, checkmate_move);
    else
      checkmate = searcher.isWinningStateSlow(limit, state, path, checkmate_move);
  }
  const Player attacker = (is_escape ? alt(turn) : turn);
  const table_t& table 
    = (null_mode ? null_searcher.getTable(attacker) : searcher.getTable(attacker));
  const CheckHashRecord *record = table.find(state.getHash());
  assert(record);

  analyze_check_result(checkmate, record, path, limit, *output);
  *output << "\t" << table.size();
  *output << "\n" << std::flush;
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
