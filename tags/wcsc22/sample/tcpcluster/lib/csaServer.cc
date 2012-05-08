/* csaServer.cc
 */
#include "csaServer.h"
#include "coordinator.h"
#include "searchNode.h"
#include "logging.h"
#include "osl/game_playing/usiState.h"
#include "osl/record/csa.h"
#include "osl/record/csaString.h"
#include "osl/record/csaIOError.h"
#include "osl/record/usi.h"
#include "osl/record/opening/openingBook.h"
#include "osl/game_playing/weightTracer.h"
#include "osl/hash/hashKey.h"
#include "osl/oslConfig.h"
#include <boost/bind/bind.hpp>
#include <boost/thread/thread.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <boost/algorithm/string/trim.hpp>
#include <boost/algorithm/string/replace.hpp>
#include <boost/algorithm/string/split.hpp>
#include <boost/filesystem/operations.hpp>
#include <boost/foreach.hpp>
#include <iostream>

void gpsshogi::CsaGameCondition::
addToCsaFile(const std::string& msg)
{
  csalines += msg;
  *csafile << msg;
}
void gpsshogi::CsaGameCondition::
csaFileFlush()
{
  *csafile << std::flush;
}


gpsshogi::CsaServer::Connection::
~Connection()
{
}

class gpsshogi::CsaServer::TcpIp : public gpsshogi::CsaServer::Connection
{
  boost::scoped_ptr<std::iostream> ios;
public:
  bool loginWithRetry(const CsaConfig& config)
  {
    while (true) {
      Logging::notice("^connecting to csa server");
      ios.reset(new boost::asio::ip::tcp::iostream
		(config.servername, config.portnumber));
      if (! *ios)
	Logging::info("^waiting csaserver ready");
      while (! *ios) {
	boost::this_thread::sleep(boost::posix_time::seconds(15));
	ios.reset(new boost::asio::ip::tcp::iostream
		  (config.servername, config.portnumber));
      }
      writeLine("LOGIN " + config.username + ' ' + config.password);
      std::string line;
      if (! readLine(line)) {
	Logging::error("^disconnected before LOGIN (retry)");
	boost::this_thread::sleep(boost::posix_time::seconds(15));
	continue;
      }
      Logging::info("^"+line);
      if (line != "LOGIN:"+config.username+" OK") {
	Logging::error("^login failed "+line);
	return false;
      }
      return true;
    }
  }
  bool readLine(std::string& line)
  {
    return getline(*ios, line);
  }
  void writeLine(const std::string& msg)
  {
    *ios << msg << "\n" << std::flush;
  }
};

class gpsshogi::CsaServer::StdIO : public gpsshogi::CsaServer::Connection
{
  boost::scoped_ptr<boost::asio::ip::tcp::iostream> ios;
public:
  bool loginWithRetry(const CsaConfig& config)
  {
    return true;
  }
  bool readLine(std::string& line)
  {
    return getline(std::cin, line);
  }
  void writeLine(const std::string& msg)
  {
    std::cout << msg << "\n" << std::flush;
  }
};

class gpsshogi::CsaServer::FileStream
  : public gpsshogi::CsaServer::Connection
{
  int in, out;
public:
  static std::string path()
  {
    return "remote-csa";
  }
  FileStream() : in(0), out(0) 
  {
  }
  static std::string id(int n) 
  {
    char s[128];
    sprintf(s, "%04d", n);
    return s;
  }
  bool loginWithRetry(const CsaConfig& config)
  {
    while (true) {
      Logging::notice("^connecting to csa server");
      in = out = 0;
      boost::filesystem::create_directory(path());
      boost::filesystem::create_directory(path()+"/in");
      boost::filesystem::create_directory(path()+"/out");
      writeLine("LOGIN " + config.username + ' ' + config.password);
      boost::this_thread::sleep(boost::posix_time::seconds(1));
      std::string line;
      if (! readLine(line)) {
	Logging::error("^retry LOGIN");
	boost::this_thread::sleep(boost::posix_time::seconds(5));
	continue;
      }
      Logging::info("^"+line);
      if (line != "LOGIN:"+config.username+" OK") {
	Logging::error("^login failed "+line);
	return false;
      }
      return true;
    }

  }
  bool readLine(std::string& line)
  {
    while (true) {
      std::ifstream is((path()+"/in/"+id(in)+".txt").c_str());
      if (is && std::getline(is, line)) {
	++in;
	return true;
      }
      // todo: inotify
      boost::this_thread::sleep(boost::posix_time::milliseconds(50));
      // retry if our first login message was cleared
      if (in == 0) {
	std::ifstream is((path()+"/out/"+id(0)+".txt").c_str());
	if (! is)
	  return false;
      }
    }
  }
  void writeLine(const std::string& msg)
  {
    std::string base = path()+"/out/"+id(out++);
    {
      std::ofstream os((base+".part").c_str());
      os << msg << "\n";
    }
    boost::filesystem::rename(base+".part", base+".txt");
  }
};



gpsshogi::CsaServer::
CsaServer(const CsaConfig& c)
  : verbose(true), config(c)
{
  current_status = WaitConnection;
}

gpsshogi::CsaServer::
~CsaServer()
{
}

void gpsshogi::CsaServer::
start()
{
  boost::thread(boost::bind(&CsaServer::playGames, this, config.games));
}

bool gpsshogi::CsaServer::
waitOpponent(int gameid)
{
  char buf[1024] = {0};
  sprintf(buf, "%03d.csa", gameid);
  game.csa_filename = buf;
  game.csafile.reset(new std::ofstream(game.csa_filename.c_str()));
  game.addToCsaFile("V2\n");

  current_status = Idle;
  std::string position = "", gamename, line, my_color;
  game.my_turn = osl::BLACK;
  game.initial_state = osl::NumEffectState();
  game.initial_moves.clear();
  game.seconds = 1500;
  game.byoyomi = 0;
  game.time_used.fill(0);

  if (config.stdio_config != "") {
    if (config.stdio_config.find("white") == 0
	|| config.stdio_config.find("WHITE") == 0)
      game.my_turn = osl::WHITE;
    return true;
  }

  bool in_game_summary = false, in_position = false;
  while (true) {
    if (! connection->readLine(line))
      return false;
    if (line.empty())
      continue;
    if (line.find("BEGIN Position") == 0) {
      in_position = true;
      // output game information to csa
      {
	game.addToCsaFile("$EVENT:" + gamename + "\n");
	boost::posix_time::time_duration td = boost::posix_time::seconds(game.seconds);
	sprintf(buf, "$TIME_LIMIT:%02d:%02d+%02d\n", 
		td.hours(), td.minutes(), game.byoyomi);
	// CAVEAT: csa format does not allow to record td.seconds()
	game.addToCsaFile(buf);
	boost::posix_time::ptime now = boost::posix_time::second_clock::local_time();
	boost::gregorian::date date = now.date();
	td = now.time_of_day();
	sprintf(buf, "$START_TIME:%04d/%02d/%02d %02d:%02d:%02d\n", 
		static_cast<int>(date.year()), date.month().as_number(), date.day().as_number(),
	       td.hours(), td.minutes(), td.seconds());
	game.addToCsaFile(buf);
      }
      continue;
    }
    if (line.find("END Position") == 0) {
      in_position = false;
      game.addToCsaFile(position);
      continue;
    }
    if (line.find("BEGIN Game_Summary") == 0) {
      in_game_summary = true;
      continue;
    }
    if (line.find("END Game_Summary") == 0) {
      in_game_summary = false;
      game.csaFileFlush();
      try {
	osl::CsaString csa(position.c_str());
	game.initial_state = csa.getInitialState();
	game.initial_moves = csa.getRecord().getMoves();
	game.state = osl::HistoryState(game.initial_state);
	BOOST_FOREACH(osl::Move move, game.initial_moves) {
	  if (! game.state.state().isValidMove(move))
	    throw osl::CsaIOError("not valid move "+osl::record::csa::show(move));
	  game.state.makeMove(move);
	}
	connection->writeLine("AGREE");
      }
      catch (osl::CsaIOError& e) {
	Logging::error(to_s("^parse failed in csa position ")+e.what());
	return false;
      }
      catch (...) {
	Logging::error("^unknown exception in csa position");
	return false;	
      }
      continue;			// wait start
    }
    if (line.find("REJECT") == 0) {
      Logging::error("^"+line);
      connection->writeLine("LOGOUT");
      return false;
    }
    if (line.find("START") == 0)
      return true;
    if (! in_game_summary)
      Logging::info("^"+line);
    const char *key = "Game_ID:";
    if (line.find(key) == 0) {
      gamename = line.substr(strlen(key));
      continue;
    }
    key = "Name"; // intentionaly exclude ':'
    if (line.find(key) == 0) {
      game.addToCsaFile("N" + line.substr(strlen(key)) + "\n");
      continue;
    }
    key = "Total_Time:";
    if (line.find(key) == 0) {
      try {
	game.seconds = boost::lexical_cast<int>(line.substr(strlen(key)));
      }
      catch (...){
	Logging::error(std::string("^parse failed in ")+key+" "+line);
	return false;
      }
      continue;
    }
    key = "Byoyomi:";
    if (line.find(key) == 0) {
      try {
	game.byoyomi = boost::lexical_cast<int>(line.substr(strlen(key)));
      }
      catch (...){
	Logging::error(std::string("^parse failed in ")+key+" "+line);
	return false;
      }
      continue;
    }
    key = "Your_Turn:";
    if (line.find(key) == 0) {
      my_color = line.substr(strlen(key));
      boost::algorithm::trim(my_color);
      if (my_color != "+" && my_color != "-") {
	Logging::error("^unknown color "+my_color);
	return false;
      }
      game.my_turn = osl::record::csa::charToPlayer(my_color[0]);
      continue;
    }
    if (in_position)
      position += line + "\n";
  }
  assert(0);
}

bool gpsshogi::
CsaServer::makeMoveFromServer()
{
  std::string line;
  if (deffered_input != "") {
    line = deffered_input;
    deffered_input = "";
  }
  else if (! connection->readLine(line)) {
    Logging::error("^read move failed");
    return false;
  }
  game.addToCsaFile(line + "\n");
  game.csaFileFlush();
  Logging::notice("s< " + line);
  if (line.find("#") != 0) {
    std::vector<std::string> elements;
    boost::algorithm::split(elements, line, boost::algorithm::is_any_of(","));
    try {
      osl::Move move = osl::record::csa::strToMove(elements[0], game.state);
      int seconds = 0;
      if (elements.size() > 1 && elements[1][0] == 'T')
	seconds = boost::lexical_cast<int>(elements[1].substr(1));
      if (move.isNormal()) {
	if (my_last_move.isNormal() && move != my_last_move) {
	  Logging::error("^unexpected response " + osl::record::csa::show(move)
			 + " while expected " +  osl::record::csa::show(my_last_move));
	  if (my_last_move.player() != move.player()) {
	    deffered_input = line; // assume missing input
	    move = my_last_move;
	    seconds = 1;
	  }
	}
	my_last_move = osl::Move();
	game.state.makeMove(move);
	game.time_used[move.player()] += seconds;
	io->post(boost::bind(&Coordinator::moveRoot, coordinator,
			     osl::record::usi::show(move)));
	return true;
      }
    }
    catch (osl::CsaIOError& e){
      Logging::error(std::string("^read move ") + line + " " + e.what());
    }
    catch (...) {
      Logging::error("^read move exception "+ line);
    }
  }
  Logging::notice("^gameend by "+line);
  if (config.stdio_config == "") {
    for (int i=0; i<2; ++i)
      if (connection->readLine(line)) {
	game.addToCsaFile(line + "\n");
	game.csaFileFlush();
	if (config.wcsc)
	  break;
      }
  }
  return false;
}

void gpsshogi::CsaServer::
playGames(int num_games)
{
  for (int i=0; i<num_games; ++i) {
    coordinator->waitReady();
    current_status = WaitConnection;
    if (config.wcsc)
      connection.reset(new FileStream());
    else if (config.stdio_config != "")
      connection.reset(new StdIO());
    else
      connection.reset(new TcpIp());
    if (! connection->loginWithRetry(config)) { // wrong password => no retry
      io->post(boost::bind(&Coordinator::prepareQuit, coordinator));
      return;
    }
    current_status = Initializing;
    if (! waitOpponent(i)) 
      goto cleanup;
    current_status = Idle;
    
    // new game
    Logging::notice("^new game");
    io->post(boost::bind(&Coordinator::newGameStart, coordinator));
    while (1) {
      osl::NumEffectState current = game.state;
      info = InterimReport();
      // my move
      if (current.turn() == game.my_turn) {
	osl::Move move = searchBestMove(); // may block
	my_last_move = move;
	std::string msg = osl::record::csa::show(move);
	std::string csa_info = "";
	if (info.best_value || ! info.pv.empty()) {
	  boost::algorithm::replace_all(last_pv, "+", " +"); 
	  boost::algorithm::replace_all(last_pv, "-", " -"); 
	  boost::algorithm::replace_all(last_pv, "%", " %");
	  csa_info = to_s(info.best_value*100/usi_pawn_value) + last_pv;
	}
	if (csa_info != "" && config.servername == "wdoor.c.u-tokyo.ac.jp")
	  msg += ",'* " + csa_info;
	connection->writeLine(msg);
	Logging::notice("S> " + msg);
	current_status = Idle;
	if (! makeMoveFromServer()) // may block
	  goto cleanup;
	if (csa_info != "")
	  game.addToCsaFile("'** " + csa_info + "\n");
      }
      // opponent's move
      assert(game.state.state().turn() == alt(game.my_turn));
      if (! makeMoveFromServer()) // may block
	goto cleanup;
      assert(game.state.state().turn() == game.my_turn);
    }
    connection->writeLine("LOGOUT");
  cleanup:
    {
      std::ofstream os((Logging::path()+"game.csa").c_str());
      os << game.csalines;
    }
    io->post(boost::bind(&Coordinator::gameFinished, coordinator));
    logDisconnected();
    connection.reset();
    game.csafile.reset();
    boost::this_thread::sleep(boost::posix_time::seconds(15));
  }
  io->post(boost::bind(&Coordinator::prepareQuit, coordinator));
}

osl::Move gpsshogi::CsaServer::
searchBestMove() 
{
  static osl::record::opening::WeightedBook book(osl::OslConfig::openingBook());
  // book
  if (osl::HashKey(game.initial_state)
      == osl::HashKey(osl::SimpleState(osl::HIRATE))
      && (int)game.state.history().size() < config.book_depth)
  {
    osl::game_playing::WeightTracer tracer
      (book, false, config.book_width_root, config.book_width);
    BOOST_FOREACH(osl::Move m, game.state.history())
      tracer.update(m);
    if (! tracer.isOutOfBook()) {
      const osl::Move best_move = tracer.selectMove();
      if (best_move.isNormal() && game.state.state().isValidMove(best_move))
	return best_move;
    }
  }

  // search
  coordinator->waitReady();
  osl::UsiState usi_state;
  usi_state.reset(game.state.initialState(), game.state.history());
  TimeCondition seconds;
  seconds.total = game.seconds;
  seconds.byoyomi_msec = game.byoyomi*1000;
  seconds.used = game.time_used[game.my_turn];
  seconds.opponent_used = game.time_used[alt(game.my_turn)];
  seconds.allow_ponder = config.ponder;
  seconds.my_turn = game.my_turn;
  boost::mutex::scoped_lock lk(mutex);
  current_status = Go;
  go_positions.push_back(usi_state.usiString());
  io->post(boost::bind(&Coordinator::handleGoInGame, coordinator,
		       go_positions.size(), go_positions.back(), seconds));
  while (bestmove_history.size() < go_positions.size())
    condition.wait(mutex);
  current_status = Idle;
  return bestmove_history.back();
}

void gpsshogi::CsaServer::
logDisconnected()
{
  Logging::notice("^stream closed");
  current_status = Disconnected;
}

void gpsshogi::CsaServer::
outputSearchResult(int position_id, const std::string& msg)
{
  osl::Move move;
  try {
    std::vector<std::string> elements;
    boost::algorithm::split(elements, msg, boost::algorithm::is_any_of(" "));
    if (elements.size() < 2 || elements[0] != "bestmove")
      throw std::logic_error("^unkown usi bestmove "+msg);
    move = osl::record::usi::strToMove(elements[1], game.state);
  }
  catch (...) {
    Logging::error("^treat %TORYO for unexpected seacrh result "+msg);
  }
  boost::mutex::scoped_lock lk(mutex);
  bestmove_history.push_back(move);
  condition.notify_all();
}

void gpsshogi::CsaServer::
outputSearchProgress(int position_id, const std::string& msg)
{
  static osl::MilliSeconds last_report;
  osl::MilliSeconds now = osl::MilliSeconds::now();
  InterimReport report;
  report.updateByInfo(msg);
  osl::HistoryState copy(game.state);
  boost::mutex::scoped_lock lk(mutex);
  info.set(copy.state().turn(), report);
  last_pv = SearchNode::toCSA(copy, info.joinPV());
  std::ostringstream ss;
  ss << std::setfill(' ') << std::setw(5)
     << info.best_value*100/usi_pawn_value
     << ' ' << last_pv << " (" << info.pv.size() << ")";
  if ((now - last_report).value() >= 5000)
    Logging::notice(ss.str());
  else
    Logging::info(ss.str());
  last_report = now;
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
