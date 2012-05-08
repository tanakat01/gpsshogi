/* usiSlave.h
 */
#ifndef GPSSHOGI_USISLAVE_H
#define GPSSHOGI_USISLAVE_H
#include "usiStatus.h"
#include "interimReport.h"
#include "osl/misc/milliSeconds.h"
#include <boost/asio/io_service.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/function/function0.hpp>
#include <boost/function/function1.hpp>
#include <set>

namespace gpsshogi
{
  class SlaveManager;
  struct WorkSpace
  {
    InterimReport interim_report;
    boost::function<void(InterimReport)> job_progress, job_finished;
    /** invoked when error */
    boost::function<void(void)> fail_handler;
    /** message listener */
    boost::function<void(std::string)> listener;
    std::string position;
    volatile int position_id;

    WorkSpace();
    ~WorkSpace();
    void reset(int owner, const std::string& position, int id,
	       boost::function<void(InterimReport)> progress, 
	       boost::function<void(InterimReport)> finished, 
	       boost::function<void(std::string)> listener);
    void reset(int owner);

    boost::function<void(void)> bindProgress();
    boost::function<void(void)> bindFinished();
    void failed();
  };
  struct SlaveStatus
  {
    osl::MilliSeconds last_access;
    volatile uint64_t node_count;
    volatile double elapsed;
    volatile UsiStatus usi;

    SlaveStatus();
    double nps() const;
    void update(const InterimReport&);
  };
  class UsiSlave : public boost::enable_shared_from_this<UsiSlave>
  {
  private:
    friend class SlaveManager;
    boost::asio::ip::tcp::socket socket;
    boost::asio::streambuf buffer_r, buffer_w;
    boost::asio::io_service& usi_queue;
    SlaveManager &manager;
    boost::system::error_code last_error;
    std::set<std::string> options;
    WorkSpace work_space;
    SlaveStatus status;
    const int slave_id;
    std::string message_waiting;
    volatile bool sending_message;
    std::string client_name;
    boost::scoped_ptr<std::ostream> local_log;
    int slave_tlp;
  public:
    UsiSlave(SlaveManager &,
	     boost::asio::io_service &io, boost::asio::io_service &u,
	     int slave_id, const std::string& client_log_dir);
    virtual ~UsiSlave();
    // initialization sequence
    void setSlaveTLP(int n) { slave_tlp = n; }
    void start();
    void sentUsi(const boost::system::error_code& ec);
    void handleOptions(const boost::system::error_code& ec);
    void sentIsReady(const boost::system::error_code& ec);
    void handleReadyOK(const boost::system::error_code& ec);
    void sentInitialGo(const boost::system::error_code& ec);
    void handleInitialBestMove(const boost::system::error_code& ec);
    
    // steady state
    void handleMessage(const boost::system::error_code& ec);
    // stop
    void stop(int go_id);

    // quit
    /** usi thread */
    void prepareQuit();
    void sentQuit(const boost::system::error_code& ec);

    UsiStatus usiStatus() const { return status.usi; }
    /** usi thread */
    void goMate(int id, const std::string& position, int millisec,
		boost::function<void(std::string)> finish_handler);
    void handleMateMessage(const std::string& msg);
    static void mateResult(boost::function<void(std::string)> output,
			   InterimReport report);

    /** usi thread */
    void go(int go_id, const std::string& position, 
	    const std::string& ignore_moves, int millisec,
	    boost::function<void(InterimReport)> progress_handler,
	    boost::function<void(InterimReport)> finish_handler,
	    int draw_value);
    void handleSearchMessage(const std::string& msg);

    /** usi thread */
    void echoIfIdle(osl::MilliSeconds now);
    void send(const std::string& msg);

    int id() const { return slave_id; }
    const std::string& name() const { return client_name; }
    void messageSent(std::string msg,
		     const boost::system::error_code& ec);
    double nps() const { return status.nps(); }
    const std::string idMark() const;
    bool isMateSolver() const 
    {
      return name().find("gpsshogi") != std::string::npos;
    }
    const boost::system::error_code& error() const 
    {
      return last_error;
    }
  private:
    void finishedGoOrGoMate(const std::string& line);
  };
  typedef boost::shared_ptr<UsiSlave> UsiSlavePtr;
}


#endif /* GPSSHOGI_USISLAVE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
