#include "osl/game_playing/gameState.h"
#include "osl/game_playing/gnuShogiClient.h"
#include "osl/game_playing/csaClient.h"
#include "osl/game_playing/bookPlayer.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/csaLogger.h"
#include "osl/game_playing/winCountTracer.h"
#include "osl/game_playing/recordTracer.h"
#include "osl/record/openingBook.h"
#include "osl/piecePairEval.h"

#include <memory>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cstdlib>
#include <unistd.h>

using namespace osl;
using namespace osl::record::opening;
using namespace osl::game_playing;

void usage(const char *program_name)
{
  std::cerr << "usage: " << program_name << " -vcsO [-l limit (search depth)] [-t table entry size] [-f initial-csafile] -k [kisen-record]"
	    << "-c csa mode (default gnushogi compatible mode)\n"
	    << "-f csa file of initiaal position\n"
	    << "-s computer plays sente (default gote)\n"
	    << "-k using kisen record for opening book\n"
	    << "-O don't use opening book\n"
	    << "-v verbose\n"
	    << "\n";
  exit(1);
}

const char *pair_table_filename = OSL_DATADIR "sibling-attack.pair";

WinCountBook& makeWinCountBook()
{
  static const char *book_filename = OSL_DATADIR "joseki.dat";
  static WinCountBook book(book_filename);
  return book;
}

void play(int argc,char **argv) 
{
  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  // options
  bool verbose = false;
  bool csa_mode = false;	// default: gnushogi mode
  int kisen_id = -1;		// default: don't use
  bool use_opening_book = true;
  bool sente = false;
  const char *initial_csa_file = 0;
  // search options
  int limit = 1200, initial_limit = 600, deepening_step = 200;
  int node_limit = 1600000;
  int table_size = 10000000;	// for 6GB
  int table_record_limit = -5;

  while ((c = getopt(argc, argv, "cf:l:k:Ost:vh")) != EOF)
  {
    switch(c)
    {
    case 'c':	csa_mode = true;
      break;
    case 'f':	initial_csa_file = optarg;
      break;
    case 'k':	kisen_id = atoi(optarg);
      if (kisen_id < 0)
	error_flag = true;
      break;
    case 'l':	limit = atoi(optarg);
      if (limit <= 0)
	error_flag = true;
      break;
    case 'O':	use_opening_book = false;
      break;
    case 's':	sente = true;
      break;
    case 't':	table_size = atoi(optarg);
      if (table_size <= 0)
	error_flag = true;
      break;
    case 'v':	verbose = true;
      break;
    default:	error_flag = true;
    }
  }
  if (error_flag)
    usage(program_name);
  argc -= optind;
  argv += optind;

  std::auto_ptr<OpeningBookTracer> black_book, white_book;

  if (! use_opening_book)
  {
    black_book.reset(new NullBook());
    white_book.reset(new NullBook());
  }
  else if (kisen_id >= 0)
  {
    const char *kisen_filename = OSL_DATADIR "kisen/01.kif";
    const RecordTracer tracer = 
      RecordTracer::kisenRecord(kisen_filename, kisen_id, 30, verbose);
    black_book.reset(new RecordTracer(tracer));
    white_book.reset(new RecordTracer(tracer));
  }
  else
  {
    // normal book
    black_book.reset(new WinCountTracer(makeWinCountBook(), 100, verbose));
    white_book.reset(new WinCountTracer(makeWinCountBook(), 100, verbose));
  }
  std::auto_ptr<PairMtdfPlayer> black_mtdf(new PairMtdfPlayer());
  std::auto_ptr<PairMtdfPlayer> white_mtdf(new PairMtdfPlayer());
  black_mtdf->setVerbose(verbose);
  black_mtdf->setDepthLimit(limit, initial_limit, deepening_step);
  black_mtdf->setNodeLimit(node_limit);
  black_mtdf->setTableLimit(table_size, table_record_limit);
  white_mtdf->setVerbose(verbose);
  white_mtdf->setDepthLimit(limit, initial_limit, deepening_step);
  white_mtdf->setNodeLimit(node_limit);
  white_mtdf->setTableLimit(table_size, table_record_limit);
  
  BookPlayer black(black_book.release(), black_mtdf.release());
  BookPlayer white(white_book.release(), white_mtdf.release());

  const char *output_filename = "/tmp/gpsshogi.csa";
  std::ofstream output(output_filename);
  CsaLogger logger(output);

  boost::scoped_ptr<CuiClient> client;
  if (csa_mode)
  {
    client.reset(new CsaClient(&black, &white, logger, 
			       std::cin, std::cout));
  }
  else
  {
    std::cout << "gpsshogi (compatible with GNU Shogi)\n" << std::flush;
    // signal(SIGTERM, SIG_IGN);
    client.reset(new GnuShogiClient(&black, &white, logger, 
				    std::cin, std::cout));
  }
  if (initial_csa_file)
    client->load(initial_csa_file, verbose);

  if (sente)
  {
    client->setComputerPlayer(BLACK, true);
    client->setComputerPlayer(WHITE, false);
  }
  else
  {
    client->setComputerPlayer(BLACK, false);
    client->setComputerPlayer(WHITE, true);
  }

  Piece_Pair_Eval_Table.loadFromBinaryFile(pair_table_filename);
  
  /** Ready */
  while (1)
  {
    client->run("sente", "gote");
    if (csa_mode)
      break;
  }
}


int main(int argc, char **argv)
{

  try
  {
    play(argc, argv);
  }
  catch (std::exception& e)
  {
    std::cerr << e.what() << "\n";
    return 1;
  }
  catch (...)
  {
    std::cerr << "unknown exception \n";
    return 1;
  }
  return 0;
}


// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
