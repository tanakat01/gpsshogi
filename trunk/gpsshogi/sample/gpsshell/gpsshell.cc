#include "board.h"
#include "httpclient.h"
#include "SReadline.h"
#include "osl/eval/progressEval.h"
#include "osl/state/numEffectState.h"
#include "osl/record/csa.h"
#include "osl/record/csaRecord.h"
#include "osl/record/csaIOError.h"
#include "osl/record/kisen.h"
#include "osl/record/ki2.h"
#include "osl/game_playing/alphaBetaPlayer.h"
#include "osl/game_playing/gameState.h"
#include "osl/search/searchState2.h"
#include "osl/search/moveGenerator.h"
#include "osl/rating/featureSet.h"
#include "osl/rating/ratingEnv.h"
#include "osl/c/facade.h"

#include "SReadline.h"
#include "Poco/Net/HTTPStreamFactory.h"

#include <boost/scoped_ptr.hpp>
#include <boost/function.hpp>
#include <boost/functional.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/filesystem/path.hpp>
#include <boost/filesystem/convenience.hpp>
#include <boost/algorithm/string.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <list>
#include <algorithm>
#include <sstream>
#include <fstream>
#include <cstdlib>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace osl;
using namespace swift;
using namespace boost;
using namespace std;
    
/** Global variables */

std::string GPSSHELL_HOME = "/tmp/gpsshell"; // about to change
boost::filesystem::path cache_dir;

// The following typedefs and the struct are
// for "advanced" completers
typedef function< void ( const std::vector<string>& ) > Func;
typedef pair<string, Func> Element;

static boost::scoped_ptr<osl::gpsshell::Board> board;
static std::vector<osl::gpsshell::Board> boards;
    
struct MyElement : public Element
{
    operator string () const { return first; }
    MyElement(const string& arg1, Func arg2) : Element(arg1, arg2) {}
};

typedef list<MyElement>     MyContainer;


// A functor to look for a command in the 
// container of completers
class LookupFunctor
{
public:
  // Creates a functor and memorises tokens
  LookupFunctor(const std::vector<string>& params) :
    params(params)
  {}

  // Compares the first token only
  bool operator()(const MyElement&  Element) const
  {
    return strncmp(params.begin()->c_str(),
                   (static_cast<const string&>( Element )).c_str(),
                   params.begin()->size()) == 0;
  }

private:
  const std::vector<string>& params;
};


// The 'help' command processor
class Shelp_executor
{
public:
  // Memorises the list of completers
  Shelp_executor(const MyContainer&  completers) :
    Completers(completers)
  {}

  // Prints all the completers on the std out
  void operator() (const std::vector<string>&  /*params*/)
  {
    cout << "List of the command variations:" << endl;
    for (MyContainer::const_iterator  k=Completers.begin();
          k != Completers.end(); ++k)
    {
      cout << static_cast<const string&>(*k) << endl;
    }
    cout << "Press Ctrl+D for gracefull exit" << endl;
  }
private:
  const MyContainer& Completers;
};

namespace osl
{
  namespace gpsshell
{

void pushBoard()
{
  if (!board->isInitialState())
  {
    boards.push_back(*board);
  }
}

void popBoard()
{
   if (boards.empty())
     return;
   *board = boards.back();
   boards.pop_back();
}

void rollBack(const std::vector<string>& /*params*/);
void rollBack(const std::vector<string>& /*params*/)
{
  popBoard();
}

void open(const std::vector<string>& params);
void open(const std::vector<string>& params)
{
  if (params.size() < 2) {
    std::cout << "The open command supposes a csa or kif file name" << std::endl;
    return;
  }
  const boost::filesystem::path path(params[1]);
  const std::string ext = boost::filesystem::extension(path);

  if (boost::algorithm::iequals(".csa", ext))
  {
    const CsaFile file(path.native_file_string());
    const osl::vector<Move> moves = file.getRecord().getMoves();
    board->setMoves(file.getInitialState(), moves);
  }
  else if (boost::algorithm::iequals(".ki2", ext))
  {
    const Ki2File file(path.native_file_string());
    const osl::vector<Move> moves = file.getRecord().getMoves();
    board->setMoves(file.getInitialState(), moves);
  }
  else if (boost::algorithm::iequals(".kif", ext))
  {
    size_t index = 0;
    if (params.size() == 3)
      index = boost::lexical_cast<size_t>(params[2]);
    KisenFile file(path.native_file_string());
    if (index < file.size())
      std::cout << "Opening... " << index << "/" << file.size()-1 << std::endl;
    else
    {
      std::cout << "Error: Out of range " << index << "/" << file.size()-1 <<std::endl;
      return;
    }
    const osl::vector<Move> moves = file.getMoves(index);
    board->setMoves(file.getInitialState(), moves);
  }
  board->showState();
}

void openurl(const std::vector<string>& params);
void openurl(const std::vector<string>& params)
{
  if (params.size() < 2) {
    cout << "the openurl command supposes a url" << endl;
    return;
  }

  const string& url  = params[1];
  const boost::filesystem::path temp_file 
    = cache_dir / boost::algorithm::replace_all_copy(url, "/", "_");
  if (osl::gpsshell::getFileOverHttp(url, temp_file.native_file_string()))
    return;
  std::vector<string> tokens_to_pass;
  tokens_to_pass.push_back("open");
  tokens_to_pass.push_back(temp_file.native_file_string());
  if (params.size() == 3)
    tokens_to_pass.push_back(params[2]); // index
  open(tokens_to_pass);
}

// namespace conflict
void next(const std::vector<string>& params);
void next(const std::vector<string>& params)
{
  int distance = 1;
  if (params.size() > 1) {
    std::istringstream is(params[1]);
    is >> distance;
  }
  for (int i=0; i<distance; ++i)
    board->next();
  board->showState();
}

void prev(const std::vector<string>& params);
void prev(const std::vector<string>& params)
{
  int distance = 1;
  if (params.size() > 1) {
    std::istringstream is(params[1]);
    is >> distance;
  }
  for (int i=0; i<distance; ++i)
    board->prev();
  board->showState();
}

void first(const std::vector<string>& /*params*/);
void first(const std::vector<string>& /*params*/)
{
  board->first();
  board->showState();
}

void last(const std::vector<string>& /*params*/);
void last(const std::vector<string>& /*params*/)
{
  board->last();
  board->showState();
}

void move(const std::vector<string>& params);
void move(const std::vector<string>& params)
{
  if (params.size() != 2) {
    cout << "The move command supposes a move string" << endl;
    return;
  }
  const std::string& move_string = params[1];
  osl::Move move;
  try {
    move = osl::record::csa::strToMove(move_string, board->getState());
  }
  catch (std::runtime_error& e) {
    std::cerr << "parse error " << e.what() << "\n";
    return;
  }
  if (!move.isValid() || ! board->getState().isValidMove(move))
  {
    cout << "Invalid move: " << move << endl;
    return;
  }
  if (!board->isEndOfMoves())
  {
    pushBoard();
    board->shrink();
  }
  board->move(move);
  board->showState();
}

void eval(const std::vector<string>& /*params*/);
void eval(const std::vector<string>& /*params*/)
{
  board->showEval();
}

void search(const std::vector<string>& params);
void search(const std::vector<string>& params)
{
  static const size_t time_default = 30;
  static size_t time = time_default;
  if (params.size() >= 2) 
  {
    try 
    {
      time = boost::lexical_cast<size_t>(params[1]);
    } 
    catch (boost::bad_lexical_cast& blc) 
    {
      std::cerr << blc.what() << std::endl;
      std::cerr << "USAGE: search <time_in_sec>" << std::endl
                << "time is now " << time << " "
                << "(default: " << time_default << ")"
                << std::endl;
      return;
    }
  }

  std::ostringstream os;
  os << board->getState();
  std::vector<char> move(8, '\0');
  int verbose = 1;
  ::search(os.str().c_str(), time, verbose, &move[0]);
  const std::string best_move(move.begin(), move.end());
  std::cout << best_move << std::endl;
}

void checkmate_attack(const std::vector<string>& params);
void checkmate_attack(const std::vector<string>& params)
{
  static const size_t limit_default = 20000000;
  static size_t limit = limit_default;
  if (params.size() >= 2) 
  {
    try 
    {
      limit = boost::lexical_cast<size_t>(params[1]);
    } 
    catch (boost::bad_lexical_cast& blc) 
    {
      std::cerr << blc.what() << std::endl;
      std::cerr << "USAGE: checkmate_attack <limit>" << std::endl
                << "limit is now " << limit << " "
                << "(default: " << limit_default << ")"
                << std::endl;
      return;
    }
  }
  
  std::ostringstream os;
  os << board->getState();
  std::vector<char> move(8, '\0');
  const int ret = ::checkmate_attack(os.str().c_str(), limit, &move[0]);
  if (ret)
  {
    const std::string best_move(move.begin(), move.end());
    std::cout << best_move << std::endl;
  }
  else
    std::cout << "No checkmate found" << std::endl;
}

void checkmate_escape(const std::vector<string>& params);
void checkmate_escape(const std::vector<string>& params)
{
  static const size_t limit_default = 20000000;
  static size_t limit = limit_default;
  if (params.size() >= 2) 
  {
    try 
    {
      limit = boost::lexical_cast<size_t>(params[1]);
    } 
    catch (boost::bad_lexical_cast& blc) 
    {
      std::cerr << blc.what() << std::endl;
      std::cerr << "USAGE: checkmate_escape <limit>" << std::endl
                << "limit is now " << limit << " "
                << "(default: " << limit_default << ")"
                << std::endl;
      return;
    }
  }
  
  std::ostringstream os;
  os << board->getState();
  const int ret = ::checkmate_escape(os.str().c_str(), limit);
  if (ret)
    std::cout << "Losing (Checkmated)" << std::endl;
  else
    std::cout << "No checkmate found" << std::endl;
}

void generateMoves(const std::vector<string>& params)
{
  static int limit = 1000;
  if (params.size() > 1) {
    std::istringstream is(params[1]);
    is >> limit;
  }
  static DualCheckmateSearcher<> checkmate;
  const NumEffectState state = board->getState();
  search::SearchState2 sstate(state, checkmate);
  search::MoveGenerator generator;
  search::SimpleHashRecord record;
  generator.init(limit, &record, eval::ProgressEval(state).progress32(),
		 state, Move());
  MoveLogProbVector moves;
  generator.generateAll(state.getTurn(), sstate, moves);
  std::cout << "limit " << limit << "\n";
  for (size_t i=0; i<moves.size(); ++i)
    std::cout << record::csa::show(moves[i].getMove()) 
	      << "  " << moves[i].getLogProb() << "\n";
}

void rating(const std::vector<string>& params)
{
  static int min_rate = -200;
  if (params.size() > 1) {
    std::istringstream is(params[1]);
    is >> min_rate;
  }
  static rating::StandardFeatureSet fs;
  const NumEffectState state = board->getState();
  RatingEnv e;
  RatedMoveVector moves;
  fs.generateRating(state, e, moves);
  for (size_t i=0; i<moves.size(); ++i) {
    if (moves[i].rating() < min_rate)
      break;
    std::cout << record::csa::show(moves[i].move()) 
	      << "  " << moves[i].rating() 
	      << "  " << moves[i].optimisticRating() 
	      << "\n";
  }
}

void annotate(const std::vector<string>& params)
{
  static rating::StandardFeatureSet fs;

  if (params.size() != 2) {
    cout << "The annotate command supposes a move string" << endl;
    return;
  }
  const std::string& move_string = params[1];
  osl::Move move;
  try {
    move = osl::record::csa::strToMove(move_string, board->getState());
  }
  catch (std::runtime_error& e) {
    std::cerr << "parse error " << e.what() << "\n";
    return;
  }
  const NumEffectState state = board->getState();
  if (!move.isValid() || !state.isValidMove(move)) {
    cout << "Invalid move: " << move << endl;
    return;
  }

  RatingEnv env;
  RatedMoveVector moves;
  fs.generateRating(state, env, moves);
  if (const RatedMove *found = moves.find(move)) {
    std::cout << found->rating() << " ";
  }
  std::cout << "[ " << fs.annotate(state, env, move) << " ]\n";
}

void showStates(const std::vector<string>& /*params*/);
void showStates(const std::vector<string>& /*params*/)
{
  while(board->next())
  {
    board->showState();
  }
}

void csaShow(const std::vector<string>& params)
{
  if (params.size() == 1) {
    std::cout << board->getState();
    return;
  }
  std::ofstream os(params[1].c_str());
  os << board->getState();
}

void setBlackColor(const std::vector<string>& params)
{
  if (params.size() == 2)
  {
    const std::string& color_name = params[1];
    osl::record::Color color = osl::record::Color::colorFor(color_name);
    board->setBlackColor(color);
    board->showState();
  }
}

void setWhiteColor(const std::vector<string>& params)
{
  if (params.size() == 2)
  {
    const std::string& color_name = params[1];
    osl::record::Color color = osl::record::Color::colorFor(color_name);
    board->setWhiteColor(color);
    board->showState();
  }
}

void setLastColor(const std::vector<string>& params)
{
  if (params.size() == 2)
  {
    const std::string& color_name = params[1];
    osl::record::Color color = osl::record::Color::colorFor(color_name);
    board->setLastColor(color);
    board->showState();
  }
}

} // namespace gpsshell
} // namespace osl

int main(int argc, char **argv)
{
  Poco::Net::HTTPStreamFactory::registerFactory();
  osl::eval::ProgressEval::setUp();
  
  board.reset(new gpsshell::Board());
  board->showState();

  /* Set up directories */
  // GPSSHELL_HOME
  const char * p_home_dir = getenv("HOME");
  if (p_home_dir)
    GPSSHELL_HOME = std::string(p_home_dir) + "/.gpsshell"; // boost::filesystem::path did not accept dot files.
  const boost::filesystem::path path(GPSSHELL_HOME);
  if (!boost::filesystem::exists(path))
    boost::filesystem::create_directories(path);
  // download cache 
  cache_dir = boost::filesystem::path(GPSSHELL_HOME) / "download_cache";
  if (boost::filesystem::exists(cache_dir))
    boost::filesystem::remove_all(cache_dir);
  boost::filesystem::create_directories(cache_dir);
  
  // First parameter is a file name to save / load the
  // commands history. The second is a max number of stored commands
  // Both parameters could be ommited. In this case the history size
  // will be 64 and no save/restore operations will be performed.
  SReadline reader( (path / "gpsshell").native_file_string() , 32 );

  // Completers with functions to be called
  MyContainer advanced_completers;
  // Help executor functor
  Shelp_executor help_executor(advanced_completers);

  // The following is supported:
  // - "identifiers"
  // - special identifier %file - means to perform a file name completion
  advanced_completers.push_back( MyElement( "help", 
                                           boost::bind1st( 
                                                          boost::mem_fun( &Shelp_executor::operator() 
                                                                        ), &help_executor 
                                                         ) 
                                         ) 
                              );
  advanced_completers.push_back( MyElement( "exit", 0 ) );
  advanced_completers.push_back( MyElement( "open %file", osl::gpsshell::open ) );
  advanced_completers.push_back( MyElement( "openurl",    osl::gpsshell::openurl ) );
  advanced_completers.push_back( MyElement( "next",       osl::gpsshell::next ) );
  advanced_completers.push_back( MyElement( "n",          osl::gpsshell::next ) );
  advanced_completers.push_back( MyElement( "prev",       osl::gpsshell::prev ) );
  advanced_completers.push_back( MyElement( "p",          osl::gpsshell::prev ) );
  advanced_completers.push_back( MyElement( "first",      osl::gpsshell::first ) );
  advanced_completers.push_back( MyElement( "last",       osl::gpsshell::last ) );
  advanced_completers.push_back( MyElement( "move",       osl::gpsshell::move ) );
  advanced_completers.push_back( MyElement( "rollback",   osl::gpsshell::rollBack ) );
  advanced_completers.push_back( MyElement( "eval",       osl::gpsshell::eval ) );
  advanced_completers.push_back( MyElement( "search",     osl::gpsshell::search ) );
  advanced_completers.push_back( MyElement( "checkmate_attack",     osl::gpsshell::checkmate_attack ) );
  advanced_completers.push_back( MyElement( "checkmate_escape",     osl::gpsshell::checkmate_escape ) );
  advanced_completers.push_back( MyElement( "generatemoves",     osl::gpsshell::generateMoves ) );
  advanced_completers.push_back( MyElement( "rating",     osl::gpsshell::rating ) );
  advanced_completers.push_back( MyElement( "annotate",     osl::gpsshell::annotate ) );
  advanced_completers.push_back( MyElement( "csashow",     osl::gpsshell::csaShow ) );
  advanced_completers.push_back( MyElement( "showstates", osl::gpsshell::showStates ) );
  advanced_completers.push_back( MyElement( "set_black_color", osl::gpsshell::setBlackColor ) );
  advanced_completers.push_back( MyElement( "set_white_color", osl::gpsshell::setWhiteColor ) );
  advanced_completers.push_back( MyElement( "set_last_color", osl::gpsshell::setLastColor ) );

  // Now register the completers.
  // Actually it is possible to re-register another set at any time
  reader.RegisterCompletions( advanced_completers );

  // true when we should exit
  bool end_of_input = false;
  // List of the entered tokens
  std::vector<string> tokens;
  // Search iterator
  MyContainer::iterator found = advanced_completers.end();

  while(true)
  {
    // We get the list of tokens
    reader.GetLine( "> ", tokens, end_of_input );
    if (end_of_input)
    {
      cout << "End of the session. Exiting." << endl;
      break;
    }

    if (tokens.empty())
    {
      // if no command, try the last command.
      std::vector<string> history;
      reader.GetHistory(history);
      if (!history.empty())
      {
        string last_command = history.back();
        SplitTokens(last_command, tokens);
      }
    }

    if (!tokens.empty())
    {
      if (*tokens.begin() == "exit")    break;

      found = find_if( advanced_completers.begin(), advanced_completers.end(), 
                       LookupFunctor( tokens ) );

      // If found the first token in the list of completers -
      // call the stored function
      if (found != advanced_completers.end())
      {
        if (found->second != 0) found->second(tokens);
      }
      else
      {
        cout << "Unknown command. Type 'help' for the list of acceptable commands" 
             << endl;
      }
    }
  }

  return 0;
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
