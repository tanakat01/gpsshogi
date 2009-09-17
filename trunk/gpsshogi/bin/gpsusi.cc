/* gpsusi.cc
 */
#include "gpsshogi/revision.h"
#include "osl/record/usi.h"
#include "osl/state/numEffectState.h"
#include "osl/game_playing/alphaBetaPlayer.h"
#include "osl/game_playing/gameState.h"
#include "osl/game_playing/weightTracer.h"
#include "osl/game_playing/bookPlayer.h"
#include "osl/eval/ml/openMidEndingEval.h"
#include "osl/eval/progressEval.h"
#include "osl/rating/featureSet.h"
#include "osl/record/compactBoard.h"
#include "osl/misc/ctime.h"
#include "osl/progress/ml/newProgress.h"
#include "osl/record/opening/openingBook.h"
#include "osl/oslConfig.h"
#include "osl/sennichite.h"
#include <boost/scoped_ptr.hpp>
#include <boost/thread/thread.hpp>
#include <string>
#include <sstream>
#include <iostream>
#ifdef _WIN32
#  include <malloc.h>
#endif
#ifndef NDEBUG
const bool debug=true;
#else
const bool debug=false;
#endif

using namespace osl;
boost::scoped_ptr<SimpleState> initial_state;
boost::scoped_ptr<game_playing::GameState> search_state;
MoveVector moves;
boost::scoped_ptr<game_playing::ComputerPlayer> player;
game_playing::SearchPlayer *search_player;
boost::scoped_ptr<boost::thread> search_thread;
int btime, wtime, byoyomi;
search::MoveWithComment move;

int align_success()
{
  int dummy __attribute__ ((aligned (16)));
  return (reinterpret_cast<size_t>(&dummy) % 16);
}

struct ThreadRun
{
  std::ostream& os;
  ThreadRun(std::ostream& o) : os(o) {}
  void operator()() const
    __attribute__((noinline))
#ifdef _WIN32
    __attribute__((force_align_arg_pointer))
#endif
  {
    {
      const int offset = align_success();
      if (offset) {
	std::cerr << "stack adjust error " << offset << "\n";
	return;
      }
    }
    try
    {
      const int time = (search_state->state().getTurn() == BLACK) ? btime : wtime;
      // usi does not tell us the time limit initially we have at the start position
      const int initial_time_guess = time + time / (201 - std::min(200, (int)moves.size())) * moves.size();
      move = player->selectBestMove(*search_state, initial_time_guess/1000, (initial_time_guess-time)/1000, byoyomi/1000);
    }
    catch (std::exception& e) {
      std::cerr << "search failed by exception: " << e.what() << "\n";
    }
    catch (...) {
      std::cerr << "search failed\n";
    }
    std::string result = "bestmove " + record::usi::show(move.move);
    std::cout << result << "\n" << std::flush;
    if (debug)
      std::cerr << "sent: " << result << "\n";
  }
};


void do_search(std::ostream& os)
{
    static osl::record::opening::WeightedBook book(OslConfig::openingBook());
    search_player = new game_playing::AlphaBeta2OpenMidEndingEvalPlayer;
    search_player->setNextIterationCoefficient(1.7);
    if (OslConfig::isMemoryLimitEffective()) 
    {
      search_player->setTableLimit(std::numeric_limits<size_t>::max(), 200);
      search_player->setTotalCheckmateLimit(std::numeric_limits<size_t>::max());
      search_player->setNodeLimit(std::numeric_limits<size_t>::max());
    }
    else
    {
      search_player->setTableLimit(3000000, 200);
    }
    search_player->setVerbose(0);
    search_player->setDepthLimit(2000, 400, 200);
    bool use_book = true;
    {
      const SimpleState usual(HIRATE);
      if (! (record::CompactBoard(*initial_state) == record::CompactBoard(usual)))
	use_book = false;
    }
    if (use_book)
      player.reset(new game_playing::BookPlayer(new game_playing::WeightTracer(book), search_player));
    else
      player.reset(search_player);

    search_state.reset(new game_playing::GameState(*initial_state));
    for (size_t i=0; i<moves.size(); ++i) {
	player->pushMove(moves[i]);
	search_state->pushMove(moves[i]);
    }

  if (debug)
    std::cerr << "search for " << search_state->state() << "\n";

    search_thread.reset(new boost::thread(ThreadRun(os)));
}

void setOption(std::string& line) 
{
  std::istringstream ss(line);
  std::string set_option, name_str, name, value_str;
  ss >> set_option >> name_str >> name;
  
  if (name == "USI_Hash") {
    size_t value;
    ss >> value_str >> value;
    value = std::max(value, (size_t)300);
    value *= 1024*1024;
    value = std::min(value, OslConfig::memoryUseLimit());
    OslConfig::setMemoryUseLimit(value);
  }
}

#ifdef _WIN32
void play(std::istream& is, std::ostream& os) __attribute__((noinline, force_align_arg_pointer));
#endif
void play(std::istream& is, std::ostream& os)
{
    std::string line;
    std::getline(is, line);
    std::string name = "id name gpsshogi ";
#ifdef OSL_SMP
    name += "(smp) ";
#endif
    os << name << gpsshogi::gpsshogi_revision << "\n";
    os << "id author teamgps\n";
    os << "usiok\n" << std::flush;
    
    while (std::getline(is, line)) {
      if (debug) {
	const time_t now = time(0);
	char ctime_buf[64];
	std::cerr << osl::ctime_r(&now, ctime_buf);
	std::cerr << "recv: " << line << "\n" << std::flush;
      }
	if (line == "isready") {
	    eval::ml::OpenMidEndingEval::setUp();
	    progress::ml::NewProgress::setUp();
	    eval::ProgressEval::setUp();
	    rating::StandardFeatureSet::instance();
	    os << "readyok\n";
	    if (debug)
	      std::cerr << "readyok\n";
	    continue;
	}
	if (line.find("setoption") == 0) {
	  setOption(line);
	  continue;
	}
	if (line.find("usinewgame") == 0)
	    continue;
	if (line.find("position") == 0) {
	    if (! initial_state)
		initial_state.reset(new SimpleState);
	    record::usi::parse(line.substr(8), *initial_state, moves);
	    continue;
	}
	if (line.find("stop") == 0) {
	    search_player->stopSearchNow();
	    search_thread->join();
	    continue;
	}
	if (line.find("go mate") == 0) {
	    os << "checkmate notimplemented\n";
	    continue;
	}
	if (line.find("go") == 0) {
	    btime=wtime=1000; byoyomi=0;
	    std::string option;
	    std::istringstream is(line);
	    while (is >> option) {
		if (option == "btime")
		    is >> btime;
		else if (option == "wtime")
		    is >> wtime;
		else if (option == "byoyomi")
		    is >> byoyomi;
		else if (option == "infinite")
		    byoyomi = 60*60*1000; // 1hour
	    }
	    do_search(os);
	    continue;
	}
	// stop
	// ponderhit
	if (line.find("quit") == 0)
	    return;
	if (line.find("gameover"))
	    continue;
    }
}

int main()
{
    OslConfig::setUsiMode();
#if OSL_WORDSIZE == 32
    if (! OslConfig::isMemoryLimitEffective())
      osl::OslConfig::setNumCPUs(std::min(2, osl::OslConfig::numCPUs()));
#endif
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stdin, NULL, _IONBF, 0);
    play(std::cin, std::cout);
}


// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:

