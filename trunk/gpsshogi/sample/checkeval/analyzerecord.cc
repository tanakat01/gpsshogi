#include "nearKing24.h"
#include "osl/record/csaString.h"
#include "osl/record/csa.h"
#include "osl/record/record.h"
#include "osl/record/kisen.h"
#include "osl/simpleState.h"
#include "osl/perfmon.h"

#include <boost/scoped_ptr.hpp>
#include <sstream>
#include <string>
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::checkeval;
using record::ICsaRecordStream;

/**
 * @file
 * kisen file を再生しながら，局面の観測値を表示.
 * 持駒 先手 歩香桂銀金角飛 後手 歩香桂銀金角飛
 * 玉の位置, 周りの駒 PtypeO*8 (先手/後手)
 */
void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-o out] [-k kisen_file_name] "
       << endl;
  exit(1);
}

std::ostream *output = 0;

bool verbose = true;
void process_position(KisenFile&, int record_id, int move_id);

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  const char *kisen_filename = 0;
  const char *output_filename = 0;

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "k:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'k':	kisen_filename = optarg;
      break;
    case 'o':	output_filename = optarg;
      assert(output_filename);
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (! kisen_filename))
    usage(program_name);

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


void analyzeState(std::ostream& os, int record_id, int move_id, 
		  const SimpleState& state)
{
  assert((move_id < 0) ^ ((abs(move_id) % 2) == (state.getTurn() == BLACK)));
  os << record_id << " " << move_id << "\t ";
  const Player attacker = (move_id < 0) ? state.getTurn() : alt(state.getTurn());
  const Player defender = alt(attacker);
  // std::cerr << state.getTurn() << " " << attacker << "\n";
  NearKing24 castle(state, defender);
  os << castle << "\n";
}

void process_position(KisenFile& kisen_file, int record_id, int move_id)
{
  static osl::vector<Move> moves;
  static int last_record_id = -1;
  if (record_id != last_record_id)
  {
    moves = kisen_file.getMoves(record_id);
    last_record_id = record_id;
  }
  SimpleState state(HIRATE);
  for (int i=0; i<=abs(move_id); ++i)
  {
    state.doMove(moves[i]);
  }
  if (move_id < 0)
    state.changeTurn();
  analyzeState(*output, record_id, move_id, state);
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
