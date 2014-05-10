#include "curl_util.h"
#include "exception.h"
#include "logging.h"
#include "tables.h"
#include "osl/numEffectState.h"
#include "osl/record/csaRecord.h"
#include "osl/usi.h"
#include <mysql_connection.h>
#include <mysql_driver.h>
#include <curl/curl.h>
#include <boost/filesystem.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/program_options.hpp>
#include <boost/regex.hpp>
#include <cassert>
#include <exception>
#include <iostream>
#include <memory>    // unique_ptr
#include <sstream>
#include <string>
#include <vector>

namespace bf = boost::filesystem;
namespace bp = boost::program_options;

bp::variables_map vm;
sql::mysql::MySQL_Driver* driver;
std::unique_ptr<sql::Connection> con;
std::string mysql_host;

CurlPtr curl;

void tdiaryAppend(int year, int month, int day, const std::string& body)
{
  const static std::string method = "tdiaryAppend";

  CurlPtr curl(curl_easy_init());
  if (curl) {
     const boost::format ymd = boost::format("%04d%02d%02d") % year % month % day;
     std::ostringstream out;
     out << "old=" << boost::str(ymd) << 
            "&year=" << year << 
            "&month=" << month <<
            "&day=" << day <<
            "hide=false&append=add&title=" <<
            "&body=" << urlEncode(body);
     const std::string encoded_body = out.str();

     const std::string usrpwd = vm["httpauth-usrpwd"].as<std::string>();
     curl_easy_setopt(curl.get(), CURLOPT_USERPWD,    usrpwd.c_str());
     curl_easy_setopt(curl.get(), CURLOPT_HTTPAUTH,   (long)CURLAUTH_BASIC);
     curl_easy_setopt(curl.get(), CURLOPT_URL,        "http://b.kifupedia.org/update.rb");
     curl_easy_setopt(curl.get(), CURLOPT_REFERER,    "http://b.kifupedia.org/update.rb");
     curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, encoded_body.c_str());

     const CURLcode res = curl_easy_perform(curl.get());
     if (res != CURLE_OK) {
       const std::string msg(curl_easy_strerror(res));
       logError(method, msg); 
       throw GpsException(msg);
     }
  } else {
    const std::string msg("Failed to initialize cURL.");
    logError(method, msg);
    throw GpsException(msg);
  }
}


void process(const NewMoves& new_moves)
{
  const static std::string method = "process";

  logInfo(method, boost::format("Processing game_id %d [%d]") % new_moves.game_id % new_moves.nth);

  const boost::optional<Game> game = selectGameById(new_moves.game_id);

  std::string year_str;
  std::string month_str;
  std::string day_str;
  std::string hour_str;
  std::string min_str;
  std::string sec_str;
  boost::regex r("^wdoor\\+[^\\+]+\\+[^\\+]+\\+[^\\+]+\\+(\\d{4})(\\d{2})(\\d{2})(\\d{2})(\\d{2})(\\d{2})$");
  boost::smatch what;
  if (boost::regex_search(game->game_name.begin(), game->game_name.end(), what, r)) {
    year_str.assign(what[1].first, what[1].second);
    month_str.assign(what[2].first, what[2].second);
    day_str.assign(what[3].first, what[3].second);
    hour_str.assign(what[4].first, what[4].second);
    min_str.assign(what[5].first, what[5].second);
    sec_str.assign(what[6].first, what[6].second);
  } else {
    logWarn(method, boost::format("Invalid game name: %s") % game->game_name);
    return;
  }
  const int year  = boost::lexical_cast<int>(year_str);
  const int month = boost::lexical_cast<int>(month_str);
  const int day   = boost::lexical_cast<int>(day_str);

  std::istringstream csa_file(game->kifu);
  osl::record::CsaFile csa(csa_file);
  const std::string black_player = csa.load().player[osl::BLACK];
  const std::string white_player = csa.load().player[osl::WHITE];

  // Title
  std::ostringstream out;
  out << boost::str(boost::format("# %s新手 %s-%s-%s %s:%s\n") % (new_moves.nth % 2 ? black_player : white_player) % year_str % month_str % day_str % hour_str % min_str);

  // Body
  const boost::format link = boost::format(
    "http://wdoor.c.u-tokyo.ac.jp/shogi/view/index.cgi?csa=http://wdoor.c.u-tokyo.ac.jp/shogi/LATEST/%s/%s/%s/%s.csa&move_to=%d") %
    year_str % month_str % day_str % urlEncode(game->game_name) % new_moves.nth;

  out << boost::str(boost::format("[%s 対 %s %d手目](%s)\n") % black_player % white_player % new_moves.nth% boost::str(link));

  // images
  out << boost::str(boost::format("![](http://i.kifupedia.org/%s/%d.png)\n") % game->game_name % new_moves.nth);

  tdiaryAppend(year, month, day, out.str());
}

/*========== MAIN ==========*/

void printUsage(std::ostream& out, 
                char **argv,
                const bp::options_description& command_line_options)
{
  out << 
    "Usage: " << argv[0] << " [options]\n"
      << command_line_options 
      << std::endl;
}

int parseCommandLine(int argc, char **argv, 
                     bp::variables_map& vm)
{
  bp::options_description command_line_options;
  command_line_options.add_options()
    ("httpauth-usrpwd,p", bp::value<std::string>(),
                          "user:password for HTTP Auth")
    ("mysql-host",        bp::value<std::string>(&mysql_host)->default_value("localhost:3306"),
                          "MySQL database server address to connect to")
    ("mysql-user",        bp::value<std::string>(),
                          "MySQL database user to connect")
    ("mysql-password",    bp::value<std::string>(),
                          "MySQL database password to connect")
    ("help,h",            "Show help message");
  bp::positional_options_description p;

  try
  {
    bp::store(
      bp::command_line_parser(
        argc, argv).options(command_line_options).positional(p).run(), vm);
    bp::notify(vm);
    if (vm.count("help")) {
      printUsage(std::cerr, argv, command_line_options);
      return 0;
    }
    if (!vm.count("httpauth-usrpwd")) {
      printUsage(std::cerr, argv, command_line_options);
      return 0;
    }
    if (!vm.count("mysql-user")) {
      printUsage(std::cerr, argv, command_line_options);
      return 0;
    }
    if (!vm.count("mysql-password")) {
      printUsage(std::cerr, argv, command_line_options);
      return 0;
    }
  }
  catch (std::exception &e)
  {
    std::cerr << "error in parsing options" << "\n"
              << e.what() << std::endl;
    printUsage(std::cerr, argv, command_line_options);
    return 1;
  }

  return 1;
}

int main(int argc, char** argv)
{
  const static std::string method = "main";
  namespace bp = boost::program_options;

  if (!parseCommandLine(argc, argv, vm))
    exit(1);

  if (curl_global_init(CURL_GLOBAL_ALL) != CURLE_OK) {
    logError(method, "Failed to curl_global_init.");
    exit(1);
  }

  try {
    logInfo(method, boost::format("Connecting to %s...") % vm["mysql-host"].as<std::string>());

    driver = sql::mysql::get_mysql_driver_instance();
    con.reset(driver->connect(
               boost::str(boost::format("tcp://%s") % mysql_host),
               vm["mysql-user"].as<std::string>(), 
               vm["mysql-password"].as<std::string>()));
    con->setSchema("book");

    logInfo(method, "  connected."); 

    NewMoves new_moves;
    while (pickUpNewMoves(new_moves)) {
      logInfo(method, boost::format("Picked up a new move: %d %d") % new_moves.game_id % new_moves.nth);
      process(new_moves);
      sleep(3);
    }
  } catch (std::exception& e) {
    logError(method, e);
    return 1;
  }

  curl_global_cleanup();

  return 0;
}
