#include "options.h"

#include "osl/game_playing/gameState.h"
#include "osl/game_playing/gnuShogiClient.h"
#include "osl/game_playing/csaClient.h"
#include "osl/game_playing/bookPlayer.h"
#include "osl/game_playing/alphaBetaPlayer.h"
#include "osl/game_playing/speculativeSearchPlayer.h"
#include "osl/game_playing/csaLogger.h"
#include "osl/game_playing/weightTracer.h"
#include "osl/game_playing/recordTracer.h"
#include "osl/search/alphaBeta2.h" /* for EVAL_CLASS */
#include "osl/record/csaRecord.h"
#include "osl/record/csaString.h"
#include "osl/record/opening/openingBook.h"
#include "osl/state/simpleState.h"
#include "osl/eval/ppair/piecePairRawEval.h"
#include "osl/eval/progressEval.h"
#include "osl/eval/bonanza411Eval.h"
#include "osl/eval/ml/testEval.h"
#include "osl/progress/ml/testProgress.h"
#include "osl/misc/perfmon.h"
#include "osl/search/searchRecorder.h"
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
#ifdef __MINGW32__
#ifndef SIGUSR1
#define SIGUSR1 10
#endif
#include <windows.h>
#endif

using namespace osl;
using namespace osl::record::opening;
using namespace osl::game_playing;

const char *ignore_time_in_csa_file = getenv("IGNORE_TIME_IN_CSA_FILE");

SearchOptions search_options;
EvalOptions eval_options;
MatchOptions match_options("gpsshogi");
OpeningOptions opening_options;

WeightedBook& makeWeightedBook()
{
  static WeightedBook book(OslConfig::openingBook(opening_options.normal_book_filename));
  return book;
}

boost::shared_ptr<std::ofstream> makeOutput(bool ignore_id,
					    std::string filename, int id)
{
  if (! ignore_id)
  {
    std::string number = ".00";
    sprintf(&number[0], ".%02d", id % 100);
    filename += number;
  }
  boost::shared_ptr<std::ofstream> result(new std::ofstream(filename.c_str()));
  return result;
}
SearchPlayer *makePlayer(const std::string& eval_type, bool use_alpha_beta)
{
    if (OslConfig::verbose())
      std::cerr << "using alpha beta\n";
#ifndef MINIMAL
    if (eval_type == "test")
#endif
      return new AlphaBeta2TestEvalPlayer();
#ifndef MINIMAL
    if (eval_type == "bonanza411"){
      return new AlphaBeta2Bonanza411EvalPlayer();
    }
    if (eval_type != "progress")
      std::cerr << "unsupported eval type " << eval_type << "\n";
    return new AlphaBeta2ProgressEvalPlayer();
#endif
}

volatile int *force_resign_flag = 0;
void force_resign(int)
{
  if (force_resign_flag)
    *force_resign_flag = 1;
}

void benchmark(SearchPlayer&, const std::string&);
void benchmark_more(SearchPlayer&, int num_problems);

static bool game_started = false;
void play(int argc,char **argv) 
{
  int verbose = 0;
  int num_benchmark = 0;
  po::options_description other_options("Other options");
  other_options.add_options()
    ("benchmark", "test search performance")
    ("benchmark-more", 
     po::value<int>(&num_benchmark)->default_value(0),
     "number of problems for benchmark")
    ("help,h", "produce help message")
    ("verbose,v", "produce verbose output")
    ;
  po::options_description command_line_options;
  command_line_options.add(search_options.options).add(eval_options.options)
    .add(match_options.options).add(opening_options.options).add(other_options);
  po::variables_map vm;
  try
  {
    po::store(po::parse_command_line(argc, argv, command_line_options), vm);
    po::notify(vm);
    match_options.update(vm);
    opening_options.update(vm);
    verbose = vm.count("verbose");
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << command_line_options << std::endl;
    throw;
  }
  if (vm.count("help")) {
    std::cerr << command_line_options << std::endl;
    return;
  }

  if (verbose)
    std::cerr << "start up in " << (double)clock()/CLOCKS_PER_SEC
	      << "sec" << std::endl;
  if (match_options.csa_mode || vm.count("benchmark") || num_benchmark) {
    OslConfig::setVerbose(true);
    OslConfig::showOslHome();
    ++verbose;
  }
  else {
    std::cout << "gpsshogi (compatible with GNU Shogi)\n" << std::flush;
    // signal(SIGTERM, SIG_IGN);
    match_options.use_alpha_beta = true;
    search_options.search_limit = 1000;
  }
  if (verbose)
    OslConfig::setVerbose(verbose);
#ifdef OSL_SMP
  if (search_options.num_cpus > osl::OslConfig::MaxThreads) {
    std::cerr << "number of cpu exceeds max threads(" << osl::OslConfig::MaxThreads << ")\n";
    throw std::runtime_error("Number of cpus exceeds max thread failure");
  }
  osl::OslConfig::setNumCPUs(search_options.num_cpus);
  if (verbose)
    std::cerr << "use cpu " << search_options.num_cpus << "\n";
#endif

#ifndef MINIMAL
  if (eval_options.eval_random)
    OslConfig::setEvalRandom(eval_options.eval_random);
#endif
  
  const bool load_success 
#ifndef MINIMAL
    = (eval_options.eval_type == "test"
#else
    = ( true
#endif
       ? (eval_options.pair_table_filename.empty() 
	  ? eval::ml::TestEval::setUp()
	  : eval::ml::TestEval::setUp(eval_options.pair_table_filename.c_str()))
#ifndef MINIMAL
       : (eval_options.pair_table_filename.empty() 
	  ? eval::ProgressEval::setUp()
	  : eval::ProgressEval::setUp(eval_options.pair_table_filename.c_str())));
#else
       : false);
#endif
  if ( !load_success)
  {
    std::cerr << eval_options.pair_table_filename << " read error\n";
    throw std::runtime_error("evaluation function setup failure");
  }
#ifndef MINIMAL
  if (eval_options.eval_type == "test")
#endif
  {
    const bool load_success 
      = (eval_options.progress_filename.empty()
	 ? progress::ml::TestProgress::setUp()
	 : progress::ml::TestProgress::setUp(
	   eval_options.progress_filename.c_str()));
    if (! load_success)
    {
      std::cerr << "TestProgress data read error\n";
    throw std::runtime_error("TestProgress setup failure");
    }
  }
#ifndef MINIMAL
  if (eval_options.eval_type == "bonanza411")
  {
    const bool load_success 
      = (eval_options.progress_filename.empty()
	 ? eval::Bonanza411Eval::setUp()
	 : eval::Bonanza411Eval::setUp(
	   eval_options.bonanza_fv_filename.c_str()));
    if (! load_success)
    {
      std::cerr << "Bonanza411Eval data read error\n";
    throw std::runtime_error("Bonanza411Eval setup failure");
    }
  }
#endif
  if (vm.count("benchmark")) {
    std::auto_ptr<SearchPlayer> player
      (makePlayer(eval_options.eval_type, match_options.use_alpha_beta));
    search_options.setConfig(*player);
    benchmark(*player, match_options.initial_csa_file);
    return;
  }
  if (num_benchmark) {
    std::auto_ptr<SearchPlayer> player
      (makePlayer(eval_options.eval_type, match_options.use_alpha_beta));
    search_options.setConfig(*player);
    benchmark_more(*player, num_benchmark);
    return;
  }

  std::auto_ptr<OpeningBookTracer> black_book, white_book;

  if (! opening_options.use_opening_book)
  {
    black_book.reset(new NullBook());
    white_book.reset(new NullBook());
  }
  else if (opening_options.kisen_id >= 0)
  {
    const RecordTracer tracer = 
      RecordTracer::kisenRecord(opening_options.kisen_filename.c_str(), 
				opening_options.kisen_id,
				opening_options.book_moves, verbose);
    black_book.reset(new RecordTracer(tracer));
    white_book.reset(new RecordTracer(tracer));
  }
  else if (!opening_options.csa_filename.empty())
  {
    record::csa::CsaFile csa(opening_options.csa_filename);
    if (!(csa.getInitialState() == state::SimpleState(HIRATE)))
    {
      throw std::runtime_error("Initial state of CSA file must be HIRATE");
    }
    RecordTracer tracer(csa.getRecord().getMoves(), verbose);
    black_book.reset(new RecordTracer(tracer));
    white_book.reset(new RecordTracer(tracer));
  }
  else
  {
    // normal book
    if (opening_options.determinate_level > 0)
    {
      black_book.reset(new DeterminateWeightTracer(makeWeightedBook(),
                                        verbose && match_options.sente, 
                                        opening_options.determinate_level));
      white_book.reset(new DeterminateWeightTracer(makeWeightedBook(),
                                        verbose && (! match_options.sente),
                                        opening_options.determinate_level));
    } else {
      black_book.reset(new WeightTracer(makeWeightedBook(),
                                        verbose && match_options.sente,
                                        opening_options.weight_coef_for_the_initial_move,
                                        opening_options.weight_coef));
      white_book.reset(new WeightTracer(makeWeightedBook(),
                                        verbose && (! match_options.sente),
                                        opening_options.weight_coef_for_the_initial_move,
                                        opening_options.weight_coef));
    }
  }

  boost::scoped_ptr<BookPlayer> black;
  boost::scoped_ptr<BookPlayer> white;
  if (match_options.random_player)
  {
    black.reset(new BookPlayer(black_book.release(), new RandomPlayer()));
    white.reset(new BookPlayer(white_book.release(), new RandomPlayer()));
  }
  else
  {
    std::auto_ptr<SearchPlayer> black_search
      (makePlayer(eval_options.eval_type, match_options.use_alpha_beta));
    std::auto_ptr<SearchPlayer> white_search
      (makePlayer(eval_options.eval_type, match_options.use_alpha_beta));

    black_search->setVerbose(match_options.sente ? verbose*2 : 0);
    search_options.setConfig(*black_search);
    black_search->enableSavePV(match_options.save_pv);

    white_search->setVerbose((! match_options.sente) ? verbose*2 : 0);
    search_options.setConfig(*white_search);
    white_search->enableSavePV(match_options.save_pv);
  
    if (! match_options.think_opponent_time)
    {
      black.reset(new BookPlayer(black_book.release(), black_search.release()));
      white.reset(new BookPlayer(white_book.release(), white_search.release()));
    }
    else
    {
      SpeculativeSearchPlayer *black_speculative
	= new SpeculativeSearchPlayer(BLACK, black_search.release());
      black.reset(new BookPlayer(black_book.release(), black_speculative));
      SpeculativeSearchPlayer *white_speculative
	= new SpeculativeSearchPlayer(WHITE, white_search.release());
      white.reset(new BookPlayer(white_book.release(), white_speculative));
    }
  }
  black->setBookLimit(opening_options.book_moves);
  white->setBookLimit(opening_options.book_moves);

  int record_id = 0;
  boost::shared_ptr<std::ofstream> 
    output = makeOutput(match_options.csa_mode, 
			match_options.output_filename,
			record_id);
  std::auto_ptr<CsaLogger> logger(new CsaLogger(*output));

  boost::scoped_ptr<CuiClient> client;
#ifndef MINIMAL
  if (match_options.csa_mode)
#endif
  {
    CsaClient *c = new CsaClient(black.get(), white.get(), logger.release(), 
				 std::cin, std::cout);
    c->setShowMoveWithComment(match_options.send_move_with_comment);
    client.reset(c);
  }
#ifndef MINIMAL
  else {
    client.reset(new GnuShogiClient(black.get(), white.get(), logger.release(), 
				    std::cin, std::cout));
  }
#endif
  if (! ignore_time_in_csa_file)
    client->setTimeLeft(match_options.time_left, match_options.time_left);
  if (! match_options.initial_csa_file.empty())
    client->load(match_options.initial_csa_file.c_str(), verbose);
  if (ignore_time_in_csa_file)
    client->setTimeLeft(match_options.time_left, match_options.time_left);
  client->setByoyomi(match_options.byoyomi);
  
  if (match_options.sente)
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
  game_started = true;
  while (std::cin)
  {
    if (match_options.csa_mode && ! match_options.initial_csa_file.empty())
      client->run();		// do not need initial state
    else
      client->run(match_options.black_name.c_str(), 
		  match_options.white_name.c_str());
    if (match_options.csa_mode)
      break;
    
    // log 取り替え
    ++record_id;
    boost::shared_ptr<std::ofstream> 
      new_output = makeOutput(match_options.csa_mode, 
			      match_options.output_filename, record_id);
    client->resetLogger(new CsaLogger(*new_output)); // 古いloggerを利用不可にしてから
    output = new_output;	// destructor を呼ぶ
  }
}

void sleep_before_exit()
{
  std::cout << std::flush;
  std::cerr << std::flush;
  if (! game_started)
    return;
  const int seconds = 10;
  std::cerr << "sleeping " << seconds << " seconds before exit\n";
#ifdef __MINGW32__
  Sleep(seconds);
#else
  sleep(seconds);
#endif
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

void benchmark(SearchPlayer& player, const std::string& filename)
{
  player.setVerbose(2);
  player.setNextIterationCoefficient(1.0);

  NumEffectState nstate(CsaString( // gpw 2007, v.s. kakinoki shogi
			  "P1-KY-KE *  *  *  *  * -KE-OU\n"
			  "P2 *  *  * +UM-KY-GI * -GI-KY\n"
			  "P3 *  *  *  *  * -FU *  *  * \n"
			  "P4 *  * -FU-FU-FU *  *  * -FU\n"
			  "P5-FU+KE * +FU *  *  *  *  * \n"
			  "P6 *  *  *  *  * +FU+FU * +FU\n"
			  "P7+FU+FU *  * +KI * +KE+FU * \n"
			  "P8 *  *  *  * +FU * +GI+OU * \n"
			  "P9-RY-HI *  *  * +KI *  * +KY\n"
			  "P+00KA00KI00KI00FU00FU\n"
			  "P-00GI00FU00FU\n"
			  "+\n").getInitialState());
  vector<Move> moves;
  if (! filename.empty()) {
    CsaFile file(filename);
    nstate = NumEffectState(file.getInitialState());
    moves = file.getRecord().getMoves();
  }
  std::cerr << "benchmark start " << filename << "\n" << nstate << "\n";
  GameState state(nstate);
  misc::PerfMon clock;
  const int seconds = match_options.byoyomi ? match_options.byoyomi : 30;
  const Move best_move
    = player.selectBestMove(state, 0, 0, seconds).move;
  const unsigned long long cycles = clock.stop();

  const osl::search::CountRecorder& recorder = player.recorder();
  const unsigned int nodes = recorder.nodeCount();
  const unsigned int qnodes = recorder.quiescenceCount();
  misc::PerfMon::message(cycles, "search ", nodes + qnodes);
  misc::PerfMon::message(cycles, "search+checkmate ", 
			 nodes + qnodes + recorder.checkmateCount());
  if (! moves.empty()) {
    std::cerr << "  recorded ";
    for (size_t i=0; i<moves.size(); ++i) 
      std::cerr << " " << record::csa::show(moves[i]);
    std::cerr << "\n";
  }
}

void benchmark_more(SearchPlayer& player, int num_problems) 
{
  const char *selected[] = 
    {
      "../data/problems/floodgate_problems/bad_move/002.csa", // 0
      "../data/problems/floodgate_problems/bad_move/004.csa", // 1
      "../data/problems/floodgate_problems/bad_move/006.csa", // 2
      "../data/problems/floodgate_problems/bad_move/001.csa", // 3
      "../data/problems/floodgate_problems/bad_move/009.csa", // 4
      "../data/problems/floodgate_problems/bad_move/016.csa", // 5
      "../data/problems/floodgate_problems/bad_move/039.csa", // 6
      "../data/problems/floodgate_problems/bad_move/026.csa", // 7
      "../data/problems/floodgate_problems/bad_move/011.csa", // 8
      "../data/problems/floodgate_problems/bad_move/044.csa", // 9
      "../data/problems/floodgate_problems/bad_move/003.csa", // 10
      "../data/checkmate-problems/disproof-20k-200k/5.csa", // 11
      "../data/checkmate-problems/disproof-20k-200k/9.csa", // 12
      "../data/checkmate-problems/disproof-20k-200k/23.csa", // 13
      "../data/checkmate-problems/disproof-20k-200k/1.csa", // 14
      "../data/checkmate-problems/disproof-20k-200k/7.csa", // 15
    };
  const int n_selected = sizeof(selected)/sizeof(const char*);
  const char *bad_moves[] = 
    {
      "../data/problems/floodgate_problems/bad_move/001.csa", // 3
      "../data/problems/floodgate_problems/bad_move/002.csa", // 0
      "../data/problems/floodgate_problems/bad_move/003.csa", // 10
      "../data/problems/floodgate_problems/bad_move/004.csa", // 1
      "../data/problems/floodgate_problems/bad_move/005.csa", // 3
      "../data/problems/floodgate_problems/bad_move/006.csa", // 2
      "../data/problems/floodgate_problems/bad_move/007.csa", // 0
      "../data/problems/floodgate_problems/bad_move/008.csa", // 0
      "../data/problems/floodgate_problems/bad_move/009.csa", // 4
      "../data/problems/floodgate_problems/bad_move/010.csa", // 2
      "../data/problems/floodgate_problems/bad_move/011.csa", // 8
      "../data/problems/floodgate_problems/bad_move/012.csa", // 0
      "../data/problems/floodgate_problems/bad_move/013.csa", // 1
      "../data/problems/floodgate_problems/bad_move/014.csa", // 1
      "../data/problems/floodgate_problems/bad_move/015.csa", // 0
      "../data/problems/floodgate_problems/bad_move/016.csa", // 5
      "../data/problems/floodgate_problems/bad_move/017.csa", // 2
      "../data/problems/floodgate_problems/bad_move/018.csa", // 0
      "../data/problems/floodgate_problems/bad_move/019.csa", // 0
      "../data/problems/floodgate_problems/bad_move/020.csa", // 0
      "../data/problems/floodgate_problems/bad_move/021.csa", // 2
      "../data/problems/floodgate_problems/bad_move/022.csa", // 3
      "../data/problems/floodgate_problems/bad_move/023.csa", // 1
      "../data/problems/floodgate_problems/bad_move/024.csa", // 1
      "../data/problems/floodgate_problems/bad_move/025.csa", // 2
      "../data/problems/floodgate_problems/bad_move/026.csa", // 7
      "../data/problems/floodgate_problems/bad_move/027.csa", // 8
      "../data/problems/floodgate_problems/bad_move/028.csa", // 3
      "../data/problems/floodgate_problems/bad_move/029.csa", // 5
      "../data/problems/floodgate_problems/bad_move/030.csa", // 1
      "../data/problems/floodgate_problems/bad_move/031.csa", // 0
      "../data/problems/floodgate_problems/bad_move/032.csa", // 0
      "../data/problems/floodgate_problems/bad_move/033.csa", // 0
      "../data/problems/floodgate_problems/bad_move/034.csa", // 0
      "../data/problems/floodgate_problems/bad_move/035.csa", // 0
      "../data/problems/floodgate_problems/bad_move/036.csa", // 0
      "../data/problems/floodgate_problems/bad_move/037.csa", // 1
      "../data/problems/floodgate_problems/bad_move/038.csa", // 0
      "../data/problems/floodgate_problems/bad_move/039.csa", // 6
      "../data/problems/floodgate_problems/bad_move/040.csa", // 0
      "../data/problems/floodgate_problems/bad_move/041.csa", // 2
      "../data/problems/floodgate_problems/bad_move/042.csa", // 8
      "../data/problems/floodgate_problems/bad_move/043.csa", // 5
      "../data/problems/floodgate_problems/bad_move/044.csa", // 9
      "../data/problems/floodgate_problems/bad_move/045.csa", // 3
      "../data/problems/floodgate_problems/bad_move/046.csa", // 1
      "../data/problems/floodgate_problems/bad_move/047.csa", // 0
      "../data/problems/floodgate_problems/bad_move/048.csa", // 0
      "../data/problems/floodgate_problems/bad_move/049.csa", // 0
    };
  const int n_bad_moves = sizeof(bad_moves)/sizeof(const char*);
  const char *good_moves[] = 
    {
      "../data/problems/floodgate_problems/good_move/001.csa", // 0
      "../data/problems/floodgate_problems/good_move/002.csa", // 0
      "../data/problems/floodgate_problems/good_move/003.csa", // 4
      "../data/problems/floodgate_problems/good_move/004.csa", // 1
      "../data/problems/floodgate_problems/good_move/005.csa", // 2
      "../data/problems/floodgate_problems/good_move/006.csa", // 2
      "../data/problems/floodgate_problems/good_move/007.csa", // 6
      "../data/problems/floodgate_problems/good_move/008.csa", // 3
      "../data/problems/floodgate_problems/good_move/009.csa", // 6
      "../data/problems/floodgate_problems/good_move/010.csa", // 2
      "../data/problems/floodgate_problems/good_move/011.csa", // 4
      "../data/problems/floodgate_problems/good_move/012.csa", // 0
      "../data/problems/floodgate_problems/good_move/013.csa", // 10
      "../data/problems/floodgate_problems/good_move/014.csa", // 0
      "../data/problems/floodgate_problems/good_move/015.csa", // 0
      "../data/problems/floodgate_problems/good_move/016.csa", // 3
      "../data/problems/floodgate_problems/good_move/017.csa", // 0
      "../data/problems/floodgate_problems/good_move/018.csa", // 0
      "../data/problems/floodgate_problems/good_move/019.csa", // 4
      "../data/problems/floodgate_problems/good_move/020.csa", // 4
      "../data/problems/floodgate_problems/good_move/021.csa", // 0
      "../data/problems/floodgate_problems/good_move/022.csa", // 10
      "../data/problems/floodgate_problems/good_move/023.csa", // 0
      "../data/problems/floodgate_problems/good_move/024.csa", // 0
      "../data/problems/floodgate_problems/good_move/025.csa", // 3
      "../data/problems/floodgate_problems/good_move/026.csa", // 0
      "../data/problems/floodgate_problems/good_move/027.csa", // 0
      "../data/problems/floodgate_problems/good_move/028.csa", // 4
      "../data/problems/floodgate_problems/good_move/029.csa", // 4
    };
  const int n_good_moves = sizeof(good_moves)/sizeof(const char*);
  int count = 0;
  for (int i=0; i<n_selected && count < num_problems; ++i,++count)
    benchmark(player, selected[i]);
  for (int i=0; i<n_bad_moves && count < num_problems; ++i,++count)
    benchmark(player, bad_moves[i]);
  for (int i=0; i<n_good_moves && count < num_problems; ++i,++count)
    benchmark(player, good_moves[i]);
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
