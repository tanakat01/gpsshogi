#include "osl/brinkmate/searcher.h"

#include "osl/record/csaRecord.h"
#include "osl/record/csa.h"
#include "osl/state/hashEffectState.h"
#include "osl/misc/perfmon.h"
#include "osl/misc/alarm.h"
#include "osl/misc/log/htmlPerformanceLog.h"

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <unistd.h>
#include <libgen.h>
#include <signal.h>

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
void stop_search_function(int signal);
int verbose = 0;
int depth = 3;
size_t table_capacity = 20000;

boost::scoped_ptr<misc::log::HtmlPerformanceLog> logger;
int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "d:t:vh")) != EOF)
  {
    switch(c)
    {
    case 'd':	depth = atoi(optarg);
      break;
    case 't':	table_capacity = atoi(optarg);
      break;
    case 'v':	++verbose;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;

  if (error_flag || (argc < 1))
    usage(program_name);

  signal(SIGINT, stop_search_function);
  logger.reset(new misc::log::HtmlPerformanceLog("brinkmate.html", "brinkmate"));
  for (int i=0; i<argc; ++i)
  {
    process_file(argv[i]);
  }
}

volatile int stop_flag = Alarm::WATCHING;
void stop_search_function(int)
{
  stop_flag = Alarm::TIMEOUT;
}

void process_file(const char *filename)
{
  stop_flag = Alarm::WATCHING;
  std::cout << "\nloading " << filename << "\n";
  CsaFile file(filename);
  const vector<osl::Move> moves = file.getRecord().getMoves();
  HashEffectState state(file.getInitialState());

  brinkmate::Searcher searcher(state.getTurn(), table_capacity, verbose);
  searcher.setStopFlag(&stop_flag);
  misc::PerfMon clock;
  const Move result = searcher.search(state, depth);
  const unsigned long long cycles = clock.stop();
  std::cerr << record::csa::show(result) << std::endl;

  const Move correct = (moves.empty() ? Move::INVALID() : moves[0]);
  logger->record(basename(const_cast<char*>(filename)), 
		 correct, result, searcher.getCount(), 0, cycles, depth);

  if (verbose && correct.isNormal() && (result != correct))
  {
    searcher.showTree(state.getHash().newHashWithMove(correct));
  }
}


/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
