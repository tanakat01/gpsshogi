#include "osl/brinkmate/searcher.h"

#include "osl/record/csaRecord.h"
#include "osl/state/hashEffectState.h"

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::brinkmate;

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog 
       << "csa-filenames" << endl
       << endl;
  exit(1);
}

void process_file(const char *filename);
bool verbose = false;
int depth = 3;
int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "d:vh")) != EOF)
  {
    switch(c)
    {
    case 'd':	depth = atoi(optarg);
      break;
    case 'v':	verbose = true;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (argc < 1))
    usage(program_name);

  for (int i=0; i<argc; ++i)
  {
    process_file(argv[i]);
  }
}

void process_file(const char *filename)
{
  std::cout << "\nloading " << filename << "\n";
  CsaFile file(filename);
  const vector<osl::Move> moves = file.getRecord().getMoves();
  HashEffectState state(file.getInitialState());

  brinkmate::Searcher searcher(state.getTurn(), verbose);
  std::cout << std::boolalpha << searcher.search(state, depth) << std::endl;
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
