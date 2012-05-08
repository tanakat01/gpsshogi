#include "coordinator.h"
#include "searchNode.h"
#include "logging.h"
#include "osl/state/historyState.h"
#include "osl/record/csaRecord.h"
#include "osl/record/usi.h"
#include <boost/asio.hpp>
#include <boost/bind.hpp>
#include <boost/algorithm/string/trim.hpp>
#include <boost/algorithm/string/split.hpp>
#include <boost/program_options.hpp>
#include <iostream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <vector>

namespace gpsshogi
{
  class ProblemStream : public UpStream
  {
    osl::NumEffectState state;
    std::vector<std::string> filenames;
    std::vector<osl::Move> expected, output;
    int msec;
    size_t cur, ok;
    boost::mutex mutex;
    boost::condition condition;
  public:
    ProblemStream(const std::vector<std::string>& f, int m)
      : filenames(f), msec(m), cur(0), ok(0)
    {
    }
    ~ProblemStream()
    {
    }
    void start()
    {
      boost::thread thread(boost::bind(&ProblemStream::run, this));
    }
    void run()
    {
      coordinator->waitReady();
      while (output.size() < filenames.size()) {
	boost::this_thread::sleep(boost::posix_time::seconds(1));
	nextProblem();
	boost::mutex::scoped_lock lk(mutex);
	while (output.size() < expected.size())
	  condition.wait(lk);
      }
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      Logging::notice("done "+to_s(ok)+" / "+to_s(output.size()));
      io->post(boost::bind(&Coordinator::prepareQuit, coordinator));
    }
    void nextProblem()
    {
      while (cur < filenames.size()) {
	io->post(boost::bind(&Coordinator::showStatus, coordinator,
			     boost::ref(std::cerr)));
	std::string filename = filenames[cur++];
	Logging::notice("next problem "+filename);
	try {
	  osl::CsaFile file(filename);
	  state.copyFrom(osl::NumEffectState(file.getInitialState()));
	  const osl::vector<osl::Move> moves=file.getRecord().getMoves();
	  osl::Move solution = moves.size() ? moves[0] : osl::Move();
	  expected.push_back(solution);
	  std::string usi = osl::record::usi::show(state);
	  if (usi.find("position") != 0)
	    usi = "position "+usi;
	  io->post(boost::bind(&Coordinator::handleGo, coordinator,
			       cur, usi, msec));
	  return;
	}
	catch (...) {
	  Logging::error("skip " + filename);
	  expected.push_back(osl::Move());
	  output.push_back(osl::Move());
	}
      }
    }
    void outputSearchProgress(int position_id, const std::string& msg)
    {
      InterimReport report, info;
      report.updateByInfo(msg);
      osl::HistoryState copy(state);
      info.set(copy.state().turn(), report);
      std::cerr << std::setfill(' ') << std::setw(5)
		<< info.best_value*100/usi_pawn_value
		<< ' ' << SearchNode::toCSA(copy, info.joinPV()) << "\n";
    }
    void outputSearchResult(int position_id, const std::string& msg)
    {
      osl::Move move;
      try {
	std::vector<std::string> elements;
	boost::algorithm::split(elements, msg, boost::algorithm::is_any_of(" "));
	move = osl::record::usi::strToMove(elements[1], state);
      }
      catch (...) {
	Logging::error("parse failed: " + msg);
      }
      boost::mutex::scoped_lock lk(mutex);
      output.push_back(move);
      if (move == expected.back())
	++ok;
      std::cout << filenames[cur-1] << " " << osl::record::csa::show(move)
		<< " " << osl::record::csa::show(expected.back()) << " "
		<< (move == expected.back() ? "OK" : "NG") << "\n";
      condition.notify_all();
    }
  };
}


int main(int argc, char **argv)
{
  unsigned int expected_slaves;
  int parallel_io = 2, slave_tlp = 0, seconds;
  bool slave_udp_log = false;
  std::string udp_log = "", slave_log_dir="";

  namespace po = boost::program_options;
  po::options_description options("Options");
  options.add_options()
    ("slaves",
     po::value<unsigned int>(&expected_slaves)->default_value(1),
     "wait until specified number of slaves become ready")
    ("io-threads,N", po::value<int>(&parallel_io)->default_value(2),
     "parallel io.")
    ("udp-logging", po::value<std::string>(&udp_log)->default_value(""), "host:port for udp logging")
    ("slave-udp-log", po::value<bool>(&slave_udp_log)->default_value(false), "send udp log for slave-io")
    ("slave-log-directory",
     po::value<std::string>(&slave_log_dir)->default_value("io"),
     "specify where slave logs to go (\"\" for disable logging)")
    ("slave-tlp",
     po::value<int>(&slave_tlp)->default_value(0),
     "specify number of threads for all slaves, 0 for default")
    ("byoyomi,B",
     po::value<int>(&seconds)->default_value(30),
     "seconds for each problem")
    ("help,h", "produce help message")
    ;
  po::options_description hidden("Hidden options");
  hidden.add_options()
    ("search-file", po::value<std::vector<std::string> >());

  po::options_description all_options;
  all_options.add(options).add(hidden);
  po::positional_options_description p;
  p.add("search-file", -1);

  po::variables_map vm;
  std::vector<std::string> filenames;
  try
  {
    store(po::command_line_parser(argc, argv).
	  options(all_options).positional(p).run(), vm);
    notify(vm);
    if (vm.count("help")) {
      std::cout << options << std::endl;
      return 0;
    }
    filenames = vm["search-file"].as<std::vector<std::string> >();
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << options << std::endl;
    throw;
  }
  
  // option upstream(tcp or stdio), threading
  gpsshogi::Coordinator world
    (new gpsshogi::ProblemStream(filenames, seconds*1000),
     expected_slaves, parallel_io, udp_log, slave_udp_log, slave_log_dir, slave_tlp);
  try {
    world.start();
  }
  catch (std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
  return 0;    
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
