#include "osl/game_playing/gameState.h"
#include "osl/game_playing/gnuShogiClient.h"
#include "osl/game_playing/csaClient.h"
#include "osl/game_playing/bookPlayer.h"
#include "osl/game_playing/mtdfPlayer.h"
#include "osl/game_playing/alphaBetaPlayer.h"
#include "osl/game_playing/speculativeSearchPlayer.h"
#include "osl/game_playing/csaLogger.h"
#include "osl/game_playing/weightTracer.h"
#include "osl/game_playing/recordTracer.h"
#include "osl/record/opening/openingBook.h"
#include "osl/eval/ppair/piecePairRawEval.h"
#include "osl/eval/progressEval.h"
#include "osl/oslConfig.h"

#include <boost/shared_ptr.hpp>
#include <boost/lexical_cast.hpp>
#include <memory>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cstdlib>
#include <unistd.h>
#include <signal.h>

using namespace osl;
using namespace osl::record::opening;
using namespace osl::game_playing;

const char *ignore_time_in_csa_file = getenv("IGNORE_TIME_IN_CSA_FILE");

void usage(const char *program_name)
{
  std::cerr << "usage: " << program_name << " -avcrsO [-e eval(progress,piece)] [-o outputfile] [-l limit (search depth)] [-L table record limit] [-n node limit] [-t table entry size] [-T timeleft] [-f initial-csafile] [-k kisen-record] [-P [0-2]]\n"
	    << "-a use alpha beta instead of mtdf\n"
	    << "-b black-name\n"
	    << "-w white-name\n"
	    << "-c csa mode (default gnushogi compatible mode)\n"
	    << "-f csa file of initial position\n"
	    << "-s computer plays sente (default gote)\n"
	    << "-k id of kisen record for opening book\n"
	    << "-K filename of kisen record for opening book\n"
	    << "-O don't use opening book\n"
	    << "-o output csa file (default ./gpshsogi.csa)]\n"
	    << "-P speculative search with threads\n"
	    << "-r random player\n"
	    << "-R disable reuse of table\n"
	    << "-v verbose\n"
	    << "-x send move with comment\n"
	    << "\n";
  exit(1);
}

WeightedBook& makeWeightedBook()
{
  static WeightedBook book(OslConfig::openingBook());
  return book;
}

boost::shared_ptr<std::ofstream> makeOutput(bool ignore_id,
					    const char *basename, int id)
{
  std::string filename = basename;
  if (! ignore_id)
  {
    std::string number = ".00";
    sprintf(&number[0], ".%02d", id % 100);
    filename += number;
  }
  boost::shared_ptr<std::ofstream> result(new std::ofstream(filename.c_str()));
  return result;
}
SearchPlayer *makePlayer(const char *eval_type, bool use_alpha_beta)
{
  if (use_alpha_beta)
  {
    std::cerr << "using alpha beta\n";
    if (std::string("piece") == eval_type)
      return new PlainAlphaBetaPlayer();
    if (std::string("progress") != eval_type)
      std::cerr << "unsupported eval type " << eval_type << "\n";
    return new ProgressAlphaBetaPlayer();
  }
  if (std::string("piece") == eval_type)
    return new PlainMtdfPlayer();
  if (std::string("progress") != eval_type)
    std::cerr << "unsupported eval type " << eval_type << "\n";
  return new ProgressMtdfPlayer();
}

volatile int *force_resign_flag = 0;
void force_resign(int)
{
  if (force_resign_flag)
    *force_resign_flag = 1;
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
  bool use_alpha_beta = false;
  bool random_player = false;
  bool sente = false;
  bool speculative = false;	// search in opponent time
  int max_threads = 0;
  const char *initial_csa_file = 0;
  // search options
  int limit = 1200, initial_limit = 400, deepening_step = 200;
  int node_limit = 1600000;
  int table_size = 10000000;	// for 6GB
  int table_record_limit = -5;
  const char *output_filename = "./gpsshogi.csa";
  const char *black_name = "sente";
  const char *white_name = "gote";
  const char *eval_type = "progress";
  std::string kisen_filename = OslConfig::home() + "data/kisen/01.kif";
  int time_left = 1500;
  int byoyomi = 0;
  int book_moves = 30;
  bool table_reuse = true;
  bool show_move_with_comment = false;

  try
  {
    while ((c = getopt(argc, argv, "aB:b:cd:e:f:g:l:L:m:n:k:K:Oo:pP:Rrst:T:w:xvh")) != EOF)
    {
      switch(c)
      {
      case 'a':	use_alpha_beta = true;
	break;
      case 'B':	byoyomi = boost::lexical_cast<unsigned int>(optarg);
	break;
      case 'b':	black_name = optarg;
	break;
      case 'e':	eval_type = optarg;
	break;
      case 'w':	white_name = optarg;
	break;
      case 'c':	csa_mode = true;
	break;
      case 'd':	deepening_step = boost::lexical_cast<unsigned int>(optarg);
	break;
      case 'f':	initial_csa_file = optarg;
	break;
      case 'k':	kisen_id = boost::lexical_cast<unsigned int>(optarg);
	break;
      case 'K':	kisen_filename = optarg;
	break;
      case 'l':	limit = boost::lexical_cast<int>(optarg);
	if (limit <= 0)
	  error_flag = true;
	break;
      case 'L':	table_record_limit = boost::lexical_cast<int>(optarg);
	std::cerr << "table_record_limit " << table_record_limit << "\n";
	break;
      case 'm':	book_moves = boost::lexical_cast<int>(optarg);
	break;
      case 'n':	node_limit = boost::lexical_cast<int>(optarg);
	if (node_limit <= 0)
	  error_flag = true;
	break;
      case 'O':	use_opening_book = false;
	break;
      case 'o':	output_filename = optarg;
	break;
      case 'P':	speculative = true;
	max_threads = boost::lexical_cast<unsigned int>(optarg);
	break;
      case 'R':	table_reuse = false;
	break;
      case 'r':	random_player = true;
	break;
      case 's':	sente = true;
	break;
      case 't':	table_size = boost::lexical_cast<int>(optarg);
	if (table_size <= 0)
	  error_flag = true;
	break;
      case 'T':	time_left = boost::lexical_cast<unsigned int>(optarg);
	break;
      case 'v':	verbose = true;
	break;
      case 'x':	show_move_with_comment = true;
	break;
      default:	error_flag = true;
      }
    }
  }
  catch (boost::bad_lexical_cast&)
  {
    error_flag = true;
  }
  if (error_flag)
    usage(program_name);
  argc -= optind;
  argv += optind;

  if (! eval::ProgressEval::setUp())
    throw std::runtime_error("evaluation function setup failure");
  // 現在は PiecePairPieceEval がついでに初期化される

  std::auto_ptr<OpeningBookTracer> black_book, white_book;

  if (! use_opening_book)
  {
    black_book.reset(new NullBook());
    white_book.reset(new NullBook());
  }
  else if (kisen_id >= 0)
  {
    const RecordTracer tracer = 
      RecordTracer::kisenRecord(kisen_filename.c_str(), kisen_id,
				book_moves, verbose);
    black_book.reset(new RecordTracer(tracer));
    white_book.reset(new RecordTracer(tracer));
  }
  else
  {
    // normal book
    black_book.reset(new WeightTracer(makeWeightedBook(),
				      verbose && sente));
    white_book.reset(new WeightTracer(makeWeightedBook(),
				      verbose && (! sente)));
  }

  boost::scoped_ptr<BookPlayer> black;
  boost::scoped_ptr<BookPlayer> white;
  if (random_player)
  {
    black.reset(new BookPlayer(black_book.release(), new RandomPlayer()));
    white.reset(new BookPlayer(white_book.release(), new RandomPlayer()));
  }
  else
  {
    std::auto_ptr<SearchPlayer> black_search(makePlayer(eval_type, use_alpha_beta));
    std::auto_ptr<SearchPlayer> white_search(makePlayer(eval_type, use_alpha_beta));

    black_search->setVerbose(verbose && sente);
    black_search->setDepthLimit(limit, initial_limit, deepening_step);
    black_search->setNodeLimit(node_limit);
    black_search->setTableLimit(table_size, table_record_limit);
    black_search->enableTableStack(table_reuse);
    white_search->setVerbose(verbose && (! sente));
    white_search->setDepthLimit(limit, initial_limit, deepening_step);
    white_search->setNodeLimit(node_limit);
    white_search->setTableLimit(table_size, table_record_limit);
    white_search->enableTableStack(table_reuse);
  
    if (! speculative)
    {
      black.reset(new BookPlayer(black_book.release(), black_search.release()));
      white.reset(new BookPlayer(white_book.release(), white_search.release()));
    }
    else
    {
      SpeculativeSearchPlayer *black_speculative
	= new SpeculativeSearchPlayer(BLACK, black_search.release());
      black_speculative->setMaxThreads(max_threads);
      black.reset(new BookPlayer(black_book.release(), black_speculative));
      SpeculativeSearchPlayer *white_speculative
	= new SpeculativeSearchPlayer(WHITE, white_search.release());
      white_speculative->setMaxThreads(max_threads);
      white.reset(new BookPlayer(white_book.release(), white_speculative));
    }
  }
  black->setBookLimit(book_moves);
  white->setBookLimit(book_moves);

  int record_id = 0;
  boost::shared_ptr<std::ofstream> 
    output = makeOutput(csa_mode, output_filename,record_id);
  std::auto_ptr<CsaLogger> logger(new CsaLogger(*output));

  boost::scoped_ptr<CuiClient> client;
  if (csa_mode)
  {
    CsaClient *c = new CsaClient(black.get(), white.get(), logger.release(), 
				 std::cin, std::cout);
    c->setShowMoveWithComment(show_move_with_comment);
    client.reset(c);
  }
  else
  {
    std::cout << "gpsshogi (compatible with GNU Shogi)\n" << std::flush;
    // signal(SIGTERM, SIG_IGN);
    client.reset(new GnuShogiClient(black.get(), white.get(), logger.release(), 
				    std::cin, std::cout));
  }
  if (! ignore_time_in_csa_file)
    client->setTimeLeft(time_left, time_left);
  if (initial_csa_file)
    client->load(initial_csa_file, verbose);
  if (ignore_time_in_csa_file)
    client->setTimeLeft(time_left, time_left);
  client->setByoyomi(byoyomi);
  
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
  force_resign_flag = client->stopFlag();
  signal(SIGUSR1, force_resign);

  /** Ready */
  while (std::cin)
  {
    if (csa_mode && initial_csa_file)
      client->run();		// do not need initial state
    else
      client->run(black_name, white_name);
    if (csa_mode)
      break;
    
    // log 取り替え
    ++record_id;
    boost::shared_ptr<std::ofstream> 
      new_output = makeOutput(csa_mode, output_filename,record_id);
    client->resetLogger(new CsaLogger(*new_output)); // 古いloggerを利用不可にしてから
    output = new_output;	// destructor を呼ぶ
  }
}


void sleep_before_exit()
{
  std::cout << std::flush;
  std::cerr << std::flush;
  const int seconds = 10;
  std::cerr << "sleeping " << seconds << " seconds before exit\n";
  sleep(seconds);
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
    sleep_before_exit();
    return 1;
  }
  catch (...)
  {
    std::cerr << "unknown exception \n";
    sleep_before_exit();
    return 1;
  }
  sleep_before_exit();
  return 0;
}


// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
