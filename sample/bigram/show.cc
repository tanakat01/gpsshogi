/* show.cc
 */
#include "osl/category/bigramPosition.h"
#include "osl/move_generator/legalMoves.h"
#include "osl/container/moveVector.h"
#include "osl/record/csaRecord.h"
#include "osl/apply_move/applyMove.h"
#include "osl/oslConfig.h"
#include <boost/scoped_ptr.hpp>
#include <iostream>
using namespace osl;
using namespace osl::category;

boost::scoped_ptr<KingNeighborBigramTable> table;
boost::scoped_ptr<BigramHelper> helper;

void testFile(const char *file_name);

void usage(const char *prog)
{
  using namespace std;
  std::cerr << "Usage: " << prog << " csa_files\n"
	    << endl;
  exit(1);
}

int main(int argc, char **argv)
{
  table.reset(new KingNeighborBigramTable(OslConfig::home_c_str(), "attack"));
  helper.reset( new BigramHelper);

  const char *program_name = argv[0];
  bool error_flag = false;
  // extern char *optarg;
  extern int optind;
    
  char c;
  while ((c = getopt(argc, argv, "vh")) != EOF) {
    switch(c) {
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (argc < 1))
    usage(program_name);

  for (int i=0; i<argc; ++i) {
    testFile(argv[i]);
  }
}

void testFile(const char *filename)
{
  const Record record = CsaFile(filename).getRecord();
  NumEffectState state(record.getInitialState());
  const vector<osl::Move> moves=record.getMoves();

  MoveStack history;
  CategoryEnv env(&state, 500, &history);

  for (size_t i=0; i<moves.size(); ++i) {
    const Move move = moves[i];
    assert(state.isValidMove(move));

    ApplyMoveOfTurn::doMove(state, move);
    history.push(move);

    MoveLogProbVector out;
    table->generate(env, out, 1);
    if (! out.empty())
      std::cerr << state << out;
#if 0
    MoveVector sibling;
    LegalMoves::generate(state, sibling);
    for (size_t j=0; j<sibling.size(); ++j) {
      
    }
#endif
  }
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
