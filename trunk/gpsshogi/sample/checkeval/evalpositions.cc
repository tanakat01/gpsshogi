/**
 * テスト実行
 */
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
struct NearKing24Estimator2
{
  /** 攻撃側の move に対する proof_number と disproof_number を予想する */
  static void attackH(Player attacker, SimpleState& state, Move move, 
		      unsigned int& proof_number, unsigned int& disproof_number)
  {
    proof_number = 1;
    disproof_number = 1;
#if 0
    estimate(attacker, state, move, proof_number, disproof_number);
#endif
  }
      
  /** 防御側の move に対する proof_number と disproof_number を予想する */
  static void defenseH(Player attacker, SimpleState& state, Move move, 
		       unsigned int& proof_number, unsigned int& disproof_number)
  {
    proof_number = 1;
    disproof_number = 1;
#if 1
    estimate(attacker, state, move, proof_number, disproof_number);
#endif
  }
  enum { wlength = NearKing24::MAX_INDEX*NearKing24::MAX_INDEX };
  typedef CArray<double,wlength> weights_t;
  static weights_t proof_weights;
  static weights_t disproof_weights;
  static int saturate(double v)
  {
    const int val = static_cast<int>(v);
    return std::max(1, std::min(10, val));
  }
  static void estimate(Player attacker, SimpleState& state, Move move, 
		       unsigned int& proof_number, unsigned int& disproof_number)
  {
    DoUndoMoveLock lock(state, move);
    NearKing24 castle(state, alt(attacker));
    const NearKing24::instance_t a = castle.make_instance();
    const NearKing24::instance2_t a2 = castle.make_instance2(a);

    // direct mapping
    proof_number = saturate(NearKing24::dot_product(a2, &proof_weights[0]));
    disproof_number = saturate(NearKing24::dot_product(a2, &disproof_weights[0]));
#if 0
    // log mapping
    const double proof_log = NearKing24::dot_product(a2, &proof_weights[0]);
    const double proof_log_safe = proof_log*3-23;
    proof_number = (unsigned int)exp(std::min(10.0, std::max(0.0, proof_log_safe)));
    const double disproof_log
      = NearKing24::dot_product(a2, &disproof_weights[0]);
    const double disproof_log_safe = disproof_log*2.3-16;
    disproof_number = (unsigned int)exp(std::min(10.0, std::max(0.0, disproof_log_safe)));
#endif
  }

  static void load(const char *filename, weights_t& w)
  {
    std::ifstream is(filename);
    assert(is);
    for (int i=0; i<wlength; ++i)
    {
      is >> w[i];
    }
    assert(is);
  }
  static void init(const char *proof_weights_filename, 
		   const char *disproof_weights_filename)
  {
    load(proof_weights_filename, proof_weights);
    load(disproof_weights_filename, disproof_weights);
  }
};

CArray<double,NearKing24Estimator2::wlength> NearKing24Estimator2::proof_weights;
CArray<double,NearKing24Estimator2::wlength> NearKing24Estimator2::disproof_weights;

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

  // 取り合えず詰めろだけ
  // changeTurn は済んでいるはず
  {
    Move checkmate_move;
    const Player tsumero_turn = state.getTurn();
    const PathEncoding tsumero_path(tsumero_turn);
    bool tsumero;
    if (null_mode) 
      tsumero = null_searcher.isWinningStateSlow(limit, state, tsumero_path, checkmate_move);
    else
      tsumero = searcher.isWinningStateSlow(limit, state, tsumero_path, checkmate_move);
    const table_t& tsumero_table 
      = (null_mode 
	 ? null_searcher.getTable(tsumero_turn)
	 : searcher.getTable(tsumero_turn));
    const CheckHashRecord *tsumero_record = tsumero_table.find(state.getHash());
    assert(tsumero_record);

    analyze_check_result(tsumero, tsumero_record, tsumero_path, limit, *output);
    *output << "\t" << tsumero_table.size();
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
